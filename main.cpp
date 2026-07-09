/* Приложение для обработки списков объектов из файла с GUI интерфейсом через Win32API*/
#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <map>
#include <set>
#include <sstream>
#include <iomanip>

#pragma comment(lib, "comctl32.lib")
// Подключение визуальных стилей 
#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

// структура объекта
struct WorkingObject {
    std::string name;
    double x;
    double y;
    std::string type;
    double creationTime;
    double getDistance() const {
        return std::sqrt(x * x + y * y);
    }
};

std::vector<WorkingObject> objects;
int typeGroupThreshold = 3; // начальное значение N для группировки по типу
int currentSortMode = 0;    // 0=нет, 1=дистанция, 2=имя, 3=время, 4=тип
bool showGroupHeaders = true; // флаг отображения заголовков групп

// функции конвертации
std::string wstring_to_string(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
    return strTo;
}

std::wstring string_to_wstring(const std::string& str) {
    if (str.empty()) return std::wstring();
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}

bool loadFromFile(const std::wstring& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) return false;
    objects.clear();
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        WorkingObject obj;
        if (iss >> obj.name >> obj.x >> obj.y >> obj.type >> obj.creationTime) {
            objects.push_back(obj);
        }
    }
    return true;
}

bool saveToFile(const std::wstring& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) return false;
    for (const auto& obj : objects) {
        file << obj.name << " "
            << std::fixed << std::setprecision(3) << obj.x << " " << obj.y << " "
            << obj.type << " "
            << std::fixed << std::setprecision(5) << obj.creationTime << "\n";
    }
    return true;
}

// группировка по расстоянию
std::wstring getDistanceGroup(double dist) {
    if (dist < 100) return L"До 100 ед.";
    if (dist < 1000) return L"До 1000 ед.";
    if (dist < 10000) return L"До 10000 ед.";
    return L"Слишком далеко";
}

void sortByDistance() {
    std::map<std::wstring, std::vector<WorkingObject>> groups;
    for (const auto& obj : objects) {
        std::wstring groupName = getDistanceGroup(obj.getDistance());
        groups[groupName].push_back(obj);
    }
    objects.clear();
    std::vector<std::wstring> order = { L"До 100 ед.", L"До 1000 ед.", L"До 10000 ед.", L"Слишком далеко" };
    for (const auto& groupName : order) {
        if (groups.find(groupName) != groups.end()) {
            auto& vec = groups[groupName];
            std::sort(vec.begin(), vec.end(), [](const WorkingObject& a, const WorkingObject& b) {
                return a.getDistance() < b.getDistance();
                });
            for (const auto& obj : vec) {
                objects.push_back(obj);
            }
        }
    }
    currentSortMode = 1;
}

// группировка по имени
bool isCyrillic(wchar_t c) {
    return (c >= L'А' && c <= L'Я') || (c >= L'а' && c <= L'я') || c == L'Ё' || c == L'ё';
}

std::wstring getNameGroup(const std::string& name) {
    if (name.empty()) return L"#";
    std::wstring wname = string_to_wstring(name);
    wchar_t first = wname[0];
    if (isCyrillic(first)) {
        wchar_t upper = (first >= L'а' && first <= L'я') ? (first - L'а' + L'А') : first;
        if (upper == L'Ё') upper = L'Е';
        return std::wstring(1, upper);
    }
    return L"#";
}

void sortByName() {
    std::map<std::wstring, std::vector<WorkingObject>> groups;
    for (const auto& obj : objects) {
        std::wstring groupName = getNameGroup(obj.name);
        groups[groupName].push_back(obj);
    }
    objects.clear();
    std::vector<std::wstring> keys;
    for (const auto& pair : groups) {
        keys.push_back(pair.first);
    }
    std::sort(keys.begin(), keys.end(), [](const std::wstring& a, const std::wstring& b) {
        if (a == L"#") return false;
        if (b == L"#") return true;
        return a < b;
        });
    for (const auto& key : keys) {
        auto& vec = groups[key];
        std::sort(vec.begin(), vec.end(), [](const WorkingObject& a, const WorkingObject& b) {
            return a.name < b.name;
            });
        for (const auto& obj : vec) {
            objects.push_back(obj);
        }
    }
    currentSortMode = 2;
}

// группировка по времени 
std::wstring getTimeGroup(double creationTime) {
    time_t now = time(nullptr);
    time_t created = (time_t)creationTime;
    struct tm now_tm, created_tm;
    localtime_s(&now_tm, &now);
    localtime_s(&created_tm, &created);

    if (now_tm.tm_year == created_tm.tm_year &&
        now_tm.tm_yday == created_tm.tm_yday) {
        return L"Сегодня";
    }

    time_t yesterday = now - 86400;
    struct tm yesterday_tm;
    localtime_s(&yesterday_tm, &yesterday);
    if (yesterday_tm.tm_year == created_tm.tm_year &&
        yesterday_tm.tm_yday == created_tm.tm_yday) {
        return L"Вчера";
    }

    int dayOfWeek = now_tm.tm_wday == 0 ? 7 : now_tm.tm_wday;
    time_t weekStart = now - (dayOfWeek - 1) * 86400;
    struct tm weekStart_tm;
    localtime_s(&weekStart_tm, &weekStart);
    weekStart_tm.tm_hour = 0;
    weekStart_tm.tm_min = 0;
    weekStart_tm.tm_sec = 0;
    time_t weekStart_ts = mktime(&weekStart_tm);

    if (created >= weekStart_ts) {
        return L"На этой неделе";
    }
    if (now_tm.tm_year == created_tm.tm_year &&
        now_tm.tm_mon == created_tm.tm_mon) {
        return L"В этом месяце";
    }
    if (now_tm.tm_year == created_tm.tm_year) {
        return L"В этом году";
    }
    return L"Ранее";
}

void sortByTime() {
    std::map<std::wstring, std::vector<WorkingObject>> groups;
    for (const auto& obj : objects) {
        std::wstring groupName = getTimeGroup(obj.creationTime);
        groups[groupName].push_back(obj);
    }
    objects.clear();
    std::vector<std::wstring> order = { L"Сегодня", L"Вчера", L"На этой неделе", L"В этом месяце", L"В этом году", L"Ранее" };
    for (const auto& groupName : order) {
        if (groups.find(groupName) != groups.end()) {
            auto& vec = groups[groupName];
            std::sort(vec.begin(), vec.end(), [](const WorkingObject& a, const WorkingObject& b) {
                return a.creationTime < b.creationTime;
                });
            for (const auto& obj : vec) {
                objects.push_back(obj);
            }
        }
    }
    currentSortMode = 3;
}

// группировка по типу
void sortByType() {
    std::map<std::string, std::vector<WorkingObject>> typeGroups;
    for (const auto& obj : objects) {
        typeGroups[obj.type].push_back(obj);
    }
    objects.clear();
    std::vector<std::string> majorTypes;
    std::vector<WorkingObject> miscObjects;
    for (const auto& pair : typeGroups) {
        if ((int)pair.second.size() > typeGroupThreshold) {
            majorTypes.push_back(pair.first);
        }
        else {
            for (const auto& obj : pair.second) {
                miscObjects.push_back(obj);
            }
        }
    }
    std::sort(majorTypes.begin(), majorTypes.end());
    for (const auto& type : majorTypes) {
        auto& vec = typeGroups[type];
        std::sort(vec.begin(), vec.end(), [](const WorkingObject& a, const WorkingObject& b) {
            return a.name < b.name;
            });
        for (const auto& obj : vec) {
            objects.push_back(obj);
        }
    }
    if (!miscObjects.empty()) {
        std::sort(miscObjects.begin(), miscObjects.end(), [](const WorkingObject& a, const WorkingObject& b) {
            return a.name < b.name;
            });
        for (const auto& obj : miscObjects) {
            objects.push_back(obj);
        }
    }
    currentSortMode = 4;
}

// определение группы объекта
std::wstring getObjectGroup(const WorkingObject& obj) {
    switch (currentSortMode) {
    case 1: return getDistanceGroup(obj.getDistance());
    case 2: return getNameGroup(obj.name);
    case 3: return getTimeGroup(obj.creationTime);
    case 4: {
        int count = 0;
        for (const auto& o : objects) {
            if (o.type == obj.type) count++;
        }
        if (count > typeGroupThreshold) return string_to_wstring(obj.type);
        return L"Разное";
    }
    default: return L"Без группы";
    }
}

// форматирование unix time
std::wstring formatTime(double creationTime) {
    time_t t = (time_t)creationTime;
    struct tm tm;
    localtime_s(&tm, &t);
    wchar_t buf[64];
    swprintf(buf, 64, L"%02d.%02d.%04d %02d:%02d",
        tm.tm_mday, tm.tm_mon + 1, tm.tm_year + 1900, tm.tm_hour, tm.tm_min);
    return std::wstring(buf);
}

// переменные интерфейса
HWND hWndMain;
HWND hWndListView;
HWND hLblInfo;
HWND hBtnLoad, hBtnSave, hBtnAdd;
HWND hBtnSortDist, hBtnSortName, hBtnSortTime, hBtnSortType;
HWND hEditThreshold;
HWND hBtnSetThreshold;
HWND hBtnToggleGroups; 

// функции интерфейса
void UpdateListView() {
    ListView_DeleteAllItems(hWndListView);
    ListView_RemoveAllGroups(hWndListView);

    std::vector<std::wstring> groupOrder;
    std::set<std::wstring> seenGroups;

    // группы используются, если включен режим сортировки и включено отображение заголовков
    bool useGroups = (currentSortMode != 0 && showGroupHeaders);

    if (useGroups) {
        for (const auto& obj : objects) {
            std::wstring gname = getObjectGroup(obj);
            if (seenGroups.find(gname) == seenGroups.end()) {
                seenGroups.insert(gname);
                groupOrder.push_back(gname);
            }
        }

        ListView_EnableGroupView(hWndListView, TRUE);

        int groupId = 0;
        for (const auto& gname : groupOrder) {
            LVGROUP grp = { 0 };
            grp.cbSize = sizeof(grp);
            grp.mask = LVGF_HEADER | LVGF_GROUPID;
            grp.pszHeader = (LPWSTR)gname.c_str();
            grp.iGroupId = groupId;
            ListView_InsertGroup(hWndListView, -1, &grp);
            groupId++;
        }
    }
    else {
        ListView_EnableGroupView(hWndListView, FALSE);
    }

    int itemIndex = 0;
    for (const auto& obj : objects) {
        LVITEMW lvi = { 0 };
        lvi.mask = LVIF_TEXT;
        if (useGroups) {
            lvi.mask |= LVIF_GROUPID;
            std::wstring gname = getObjectGroup(obj);
            int gid = 0;
            for (size_t i = 0; i < groupOrder.size(); i++) {
                if (groupOrder[i] == gname) { gid = (int)i; break; }
            }
            lvi.iGroupId = gid;
        }
        lvi.iItem = itemIndex;
        std::wstring wname = string_to_wstring(obj.name);
        lvi.pszText = (LPWSTR)wname.c_str();
        ListView_InsertItem(hWndListView, &lvi);

        wchar_t buf[128];
        swprintf(buf, 128, L"%.2f", obj.x);
        ListView_SetItemText(hWndListView, itemIndex, 1, buf);
        swprintf(buf, 128, L"%.2f", obj.y);
        ListView_SetItemText(hWndListView, itemIndex, 2, buf);
        std::wstring wtype = string_to_wstring(obj.type);
        ListView_SetItemText(hWndListView, itemIndex, 3, (LPWSTR)wtype.c_str());
        swprintf(buf, 128, L"%.2f", obj.getDistance());
        ListView_SetItemText(hWndListView, itemIndex, 4, buf);
        std::wstring wtime = formatTime(obj.creationTime);
        ListView_SetItemText(hWndListView, itemIndex, 5, (LPWSTR)wtime.c_str());
        itemIndex++;
    }

    SetWindowTextW(hLblInfo, L"Выберите объект для отображения информации о группе");
}

void InitListViewColumns() {
    LVCOLUMNW col = { 0 };
    col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    col.cx = 120; col.pszText = (LPWSTR)L"Имя";        col.iSubItem = 0;
    ListView_InsertColumn(hWndListView, 0, &col);
    col.cx = 70;  col.pszText = (LPWSTR)L"X";           col.iSubItem = 1;
    ListView_InsertColumn(hWndListView, 1, &col);
    col.cx = 70;  col.pszText = (LPWSTR)L"Y";           col.iSubItem = 2;
    ListView_InsertColumn(hWndListView, 2, &col);
    col.cx = 100; col.pszText = (LPWSTR)L"Тип";         col.iSubItem = 3;
    ListView_InsertColumn(hWndListView, 3, &col);
    col.cx = 80;  col.pszText = (LPWSTR)L"Дистанция";   col.iSubItem = 4;
    ListView_InsertColumn(hWndListView, 4, &col);
    col.cx = 130; col.pszText = (LPWSTR)L"Время";       col.iSubItem = 5;
    ListView_InsertColumn(hWndListView, 5, &col);
}

/* загрузка файла*/
void ShowOpenDialog() {
    wchar_t szFile[260] = { 0 };
    OPENFILENAMEW ofn = { 0 };
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWndMain;
    ofn.lpstrFilter = L"Text Files\0*.txt\0All Files\0*.*\0";
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrDefExt = L"txt";
    if (GetOpenFileNameW(&ofn)) {
        if (loadFromFile(szFile)) {
            currentSortMode = 0;
            UpdateListView();
            MessageBoxW(hWndMain, L"Файл успешно загружен!", L"Успех", MB_OK | MB_ICONINFORMATION);
        }
        else {
            MessageBoxW(hWndMain, L"Ошибка загрузки файла.", L"Ошибка", MB_OK | MB_ICONERROR);
        }
    }
}

/* сохранение файла */
void ShowSaveDialog() {
    wchar_t szFile[260] = { 0 };
    OPENFILENAMEW ofn = { 0 };
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWndMain;
    ofn.lpstrFilter = L"Text Files\0*.txt\0All Files\0*.*\0";
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
    ofn.lpstrDefExt = L"txt";
    if (GetSaveFileNameW(&ofn)) {
        if (saveToFile(szFile)) {
            MessageBoxW(hWndMain, L"Файл успешно сохранен!", L"Успех", MB_OK | MB_ICONINFORMATION);
        }
        else {
            MessageBoxW(hWndMain, L"Ошибка сохранения файла.", L"Ошибка", MB_OK | MB_ICONERROR);
        }
    }
}

// --- Окно добавления объекта ---
HWND hAddWnd;
HWND hEdits[5];
LRESULT CALLBACK AddWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        const wchar_t* labels[] = { L"Имя:", L"X:", L"Y:", L"Тип:", L"Время (timestamp):" };
        for (int i = 0; i < 5; ++i) {
            CreateWindowW(L"STATIC", labels[i], WS_VISIBLE | WS_CHILD, 10, 15 + i * 35, 130, 20, hwnd, NULL, NULL, NULL);
            hEdits[i] = CreateWindowW(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 145, 10 + i * 35, 180, 25, hwnd, NULL, NULL, NULL);
        }
        CreateWindowW(L"BUTTON", L"Добавить", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON, 100, 195, 100, 30, hwnd, (HMENU)1, NULL, NULL);
        CreateWindowW(L"BUTTON", L"Отмена", WS_VISIBLE | WS_CHILD, 220, 195, 100, 30, hwnd, (HMENU)2, NULL, NULL);
        break;
    }
    case WM_COMMAND: {
        if (LOWORD(wParam) == 1) {
            wchar_t buf[256];
            WorkingObject obj;
            GetWindowTextW(hEdits[0], buf, 256); obj.name = wstring_to_string(buf);
            GetWindowTextW(hEdits[1], buf, 256); obj.x = std::stod(buf);
            GetWindowTextW(hEdits[2], buf, 256); obj.y = std::stod(buf);
            GetWindowTextW(hEdits[3], buf, 256); obj.type = wstring_to_string(buf);
            GetWindowTextW(hEdits[4], buf, 256); obj.creationTime = std::stod(buf);
            objects.push_back(obj);
            UpdateListView();
            DestroyWindow(hwnd);
        }
        if (LOWORD(wParam) == 2) {
            DestroyWindow(hwnd);
        }
        break;
    }
    case WM_DESTROY: {
        hAddWnd = NULL;
        break;
    }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void ShowAddDialog() {
    if (hAddWnd) return;
    WNDCLASSW wc = { 0 };
    wc.lpfnWndProc = AddWndProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = L"AddObjClass";
    RegisterClassW(&wc);
    hAddWnd = CreateWindowW(L"AddObjClass", L"Добавить объект", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, 360, 270, hWndMain, NULL, GetModuleHandle(NULL), NULL);
}

// --- Главная процедура окна ---
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        int btnWidth = 125, btnHeight = 30, spacing = 10, yPos = 10;
        hBtnLoad = CreateWindowW(L"BUTTON", L"Загрузить", WS_VISIBLE | WS_CHILD, spacing, yPos, btnWidth, btnHeight, hwnd, (HMENU)1, NULL, NULL);
        hBtnSave = CreateWindowW(L"BUTTON", L"Сохранить", WS_VISIBLE | WS_CHILD, spacing * 2 + btnWidth, yPos, btnWidth, btnHeight, hwnd, (HMENU)2, NULL, NULL);
        hBtnAdd = CreateWindowW(L"BUTTON", L"Добавить", WS_VISIBLE | WS_CHILD, spacing * 3 + btnWidth * 2, yPos, btnWidth, btnHeight, hwnd, (HMENU)3, NULL, NULL);

        yPos += btnHeight + 10;
        hBtnSortDist = CreateWindowW(L"BUTTON", L"Сорт. по Дист.", WS_VISIBLE | WS_CHILD, spacing, yPos, btnWidth, btnHeight, hwnd, (HMENU)4, NULL, NULL);
        hBtnSortName = CreateWindowW(L"BUTTON", L"Сорт. по Имени", WS_VISIBLE | WS_CHILD, spacing * 2 + btnWidth, yPos, btnWidth, btnHeight, hwnd, (HMENU)5, NULL, NULL);
        hBtnSortTime = CreateWindowW(L"BUTTON", L"Сорт. по Времени", WS_VISIBLE | WS_CHILD, spacing * 3 + btnWidth * 2, yPos, btnWidth, btnHeight, hwnd, (HMENU)6, NULL, NULL);
        hBtnSortType = CreateWindowW(L"BUTTON", L"Сорт. по Типу", WS_VISIBLE | WS_CHILD, spacing * 4 + btnWidth * 3, yPos, btnWidth, btnHeight, hwnd, (HMENU)7, NULL, NULL);

        yPos += btnHeight + 10;
        CreateWindowW(L"STATIC", L"N для типа:", WS_VISIBLE | WS_CHILD, spacing, yPos + 5, 80, 20, hwnd, NULL, NULL, NULL);
        hEditThreshold = CreateWindowW(L"EDIT", L"3", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_NUMBER, spacing + 85, yPos, 40, 25, hwnd, (HMENU)10, NULL, NULL);
        hBtnSetThreshold = CreateWindowW(L"BUTTON", L"Применить", WS_VISIBLE | WS_CHILD, spacing + 130, yPos, 90, 25, hwnd, (HMENU)11, NULL, NULL);

        // Новая кнопка для переключения заголовков групп
        hBtnToggleGroups = CreateWindowW(L"BUTTON", L"Скрыть группы", WS_VISIBLE | WS_CHILD, spacing + 225, yPos, 120, 25, hwnd, (HMENU)12, NULL, NULL);

        yPos += btnHeight + 10;

        hLblInfo = CreateWindowW(L"STATIC", L"Выберите объект для отображения информации о группе",
            WS_VISIBLE | WS_CHILD | SS_CENTERIMAGE | WS_BORDER,
            spacing, yPos, 800, 25, hwnd, NULL, NULL, NULL);

        yPos += 35;

        hWndListView = CreateWindowW(L"SysListView32", L"", WS_VISIBLE | WS_CHILD | LVS_REPORT | LVS_SHOWSELALWAYS | WS_BORDER,
            spacing, yPos, 100, 100, hwnd, NULL, NULL, NULL);
        InitListViewColumns();
        ListView_SetExtendedListViewStyle(hWndListView, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
        break;
    }
    case WM_SIZE: {
        RECT rc;
        GetClientRect(hwnd, &rc);
        int listTop = 150;
        int listHeight = rc.bottom - listTop - 10;
        int listWidth = rc.right - 20;

        MoveWindow(hLblInfo, 10, 120, listWidth, 25, TRUE);
        MoveWindow(hWndListView, 10, listTop, listWidth, listHeight, TRUE);
        break;
    }
    case WM_NOTIFY: {
        LPNMHDR pnmh = (LPNMHDR)lParam;
        if (pnmh->hwndFrom == hWndListView && pnmh->code == LVN_ITEMCHANGED) {
            LPNMLISTVIEW pnmv = (LPNMLISTVIEW)lParam;
            if (pnmv->uChanged & LVIF_STATE) {
                int selectedCount = ListView_GetSelectedCount(hWndListView);
                if (selectedCount > 0) {
                    int selIdx = ListView_GetNextItem(hWndListView, -1, LVNI_SELECTED);
                    if (selIdx != -1 && selIdx < (int)objects.size()) {
                        const WorkingObject& obj = objects[selIdx];
                        std::wstring groupName = getObjectGroup(obj);
                        std::wstring info = L"Текущая группа: " + groupName + L" | Выбрано объектов: " + std::to_wstring(selectedCount);
                        SetWindowTextW(hLblInfo, info.c_str());
                    }
                }
                else {
                    SetWindowTextW(hLblInfo, L"Выберите объект для отображения информации о группе");
                }
            }
        }
        break;
    }
    case WM_COMMAND: {
        int wmId = LOWORD(wParam);
        if (wmId == 1) ShowOpenDialog();
        else if (wmId == 2) ShowSaveDialog();
        else if (wmId == 3) ShowAddDialog();
        else if (wmId == 4) {
            sortByDistance();
            UpdateListView();
        }
        else if (wmId == 5) {
            sortByName();
            UpdateListView();
        }
        else if (wmId == 6) {
            sortByTime();
            UpdateListView();
        }
        else if (wmId == 7) {
            sortByType();
            UpdateListView();
        }
        else if (wmId == 11) {
            wchar_t buf[32];
            GetWindowTextW(hEditThreshold, buf, 32);
            typeGroupThreshold = std::stoi(buf);
            MessageBoxW(hWndMain, L"Порог обновлен!", L"Успех", MB_OK | MB_ICONINFORMATION);
        }
        // Обработка нажатия на кнопку переключения групп
        else if (wmId == 12) {
            showGroupHeaders = !showGroupHeaders;
            SetWindowTextW(hBtnToggleGroups, showGroupHeaders ? L"Скрыть группы" : L"Показать группы");
            UpdateListView();
        }
        break;
    }
    case WM_DESTROY: {
        PostQuitMessage(0);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// --- Точка входа ---
int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow) {
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icex);

    WNDCLASSW wc = { 0 };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"MainWndClass";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassW(&wc);

    hWndMain = CreateWindowW(L"MainWndClass", L"Система обработки списков объектов",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 850, 600,
        NULL, NULL, hInstance, NULL);

    ShowWindow(hWndMain, nCmdShow);
    UpdateWindow(hWndMain);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}