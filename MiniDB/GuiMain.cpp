// Windows headers must come first (before "using namespace std" in our headers)
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_win32.h"
#include "imgui/imgui_impl_dx11.h"

#include <string>
#include <vector>
#include <algorithm>
#include <cstdio>
#include "Database.h"
#include "FileHandler.h"
#include "Sorter.h"
#include "History.h"
using namespace std;

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dwmapi.lib")
// no black console window, and keep using main()
#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

// ---------------------------------------------------------------
//  DirectX 11 setup (standard boilerplate)
// ---------------------------------------------------------------
static ID3D11Device* g_device = nullptr;
static ID3D11DeviceContext* g_context = nullptr;
static IDXGISwapChain* g_swap = nullptr;
static ID3D11RenderTargetView* g_rtv = nullptr;
static UINT g_resizeW = 0, g_resizeH = 0;

static void CreateRTV() {
    ID3D11Texture2D* back = nullptr;
    g_swap->GetBuffer(0, IID_PPV_ARGS(&back));
    g_device->CreateRenderTargetView(back, nullptr, &g_rtv);
    back->Release();
}

static void CleanupRTV() {
    if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; }
}

static bool CreateDevice(HWND hwnd) {
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL level;
    const D3D_FEATURE_LEVEL levels[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        levels, 2, D3D11_SDK_VERSION, &sd, &g_swap, &g_device, &level, &g_context);
    if (hr == DXGI_ERROR_UNSUPPORTED)   // no graphics hardware: use software renderer
        hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
            levels, 2, D3D11_SDK_VERSION, &sd, &g_swap, &g_device, &level, &g_context);
    if (FAILED(hr)) return false;
    CreateRTV();
    return true;
}

static LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;
    switch (msg) {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED) return 0;
        g_resizeW = LOWORD(lParam);
        g_resizeH = HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) return 0;
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

// ---------------------------------------------------------------
//  Helpers
// ---------------------------------------------------------------
static string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t");
    return s.substr(a, b - a + 1);
}

// same rules as the console version: no spaces, no file-name characters
static bool validName(const string& s, string& err) {
    if (s.empty()) { err = "Name cannot be empty."; return false; }
    if (s.find_first_of(" \t") != string::npos) { err = "Spaces are not allowed, use an underscore."; return false; }
    if (s.find_first_of("\\/:*?\"<>|") != string::npos) { err = "Name has a character that is not allowed."; return false; }
    return true;
}

// ---------------------------------------------------------------
//  The application (all the GUI state lives here)
// ---------------------------------------------------------------
struct App {
    Database db;
    History history;

    string selected;      // name of the selected table
    string fieldsFor;     // which table the input boxes were built for
    string status = "Ready.";

    char newName[64] = "";
    char newCols[256] = "";

    char keyBuf[32] = "";
    vector<vector<char>> valBufs;
    int selectedKey = -1;

    int sortCol = 0;
    int filterCol = 0;    // 0 = no filter
    char filterText[64] = "";

    void resetFields(Table* t) {
        keyBuf[0] = '\0';
        int n = t ? (int)t->getColumns().size() - 1 : 0;
        valBufs.assign(n < 0 ? 0 : n, vector<char>(128, 0));
        selectedKey = -1;
        sortCol = 0;
        filterCol = 0;
        filterText[0] = '\0';
    }

    void loadForm(const Record& r) {
        snprintf(keyBuf, sizeof(keyBuf), "%d", r.id);
        for (size_t i = 0; i < valBufs.size() && i < r.values.size(); i++)
            snprintf(valBufs[i].data(), valBufs[i].size(), "%s", r.values[i].c_str());
        selectedKey = r.id;
    }

    bool readKey(int& out) {
        string s = trim(keyBuf);
        if (s.empty()) { status = "Enter the key first."; return false; }
        try {
            size_t pos;
            out = stoi(s, &pos);
            if (pos != s.size()) throw 1;
            return true;
        }
        catch (...) {
            status = "The key must be a whole number.";
            return false;
        }
    }

    bool readValues(Table* t, vector<string>& vals) {
        vals.clear();
        for (size_t i = 0; i < valBufs.size(); i++) {
            string v = trim(valBufs[i].data());
            if (v.empty()) {
                status = t->getColumns()[i + 1] + " cannot be empty.";
                return false;
            }
            vals.push_back(v);
        }
        return true;
    }

    // ---------------- left side: tables + history ----------------
    void drawLeft() {
        ImGui::Text("Tables");
        vector<string> names = db.getTableNames();
        sort(names.begin(), names.end());
        ImGui::BeginChild("tablelist", ImVec2(0, 150), true);
        for (const string& n : names) {
            if (ImGui::Selectable(n.c_str(), n == selected)) selected = n;
        }
        ImGui::EndChild();

        if (ImGui::Button("Drop selected table") && !selected.empty())
            ImGui::OpenPopup("Confirm drop");
        if (ImGui::BeginPopupModal("Confirm drop", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Delete table %s and all its records?", selected.c_str());
            if (ImGui::Button("Yes, drop")) {
                string name = selected;
                if (db.dropTable(name)) {
                    remove((name + ".txt").c_str());
                    history.add("Dropped table " + name);
                    status = "Table " + name + " dropped.";
                }
                selected = "";
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        ImGui::Separator();
        ImGui::Text("Create table");
        ImGui::InputText("Name", newName, sizeof(newName));
        ImGui::InputTextWithHint("Columns", "id,item,price", newCols, sizeof(newCols));
        ImGui::TextWrapped("First column is the whole-number key.");
        if (ImGui::Button("Create table")) createTable();

        ImGui::Separator();
        if (ImGui::Button("Save all")) {
            FileHandler::saveAll(db);
            status = "All tables saved.";
        }

        ImGui::Separator();
        ImGui::Text("History (newest first)");
        ImGui::BeginChild("history", ImVec2(0, 0), true);
        vector<string> h = history.getAll();
        for (int i = (int)h.size() - 1; i >= 0; i--)
            ImGui::TextWrapped("%s", h[i].c_str());
        ImGui::EndChild();
    }

    void createTable() {
        string name = trim(newName), err;
        if (!validName(name, err)) { status = err; return; }
        if (db.getTable(name) != nullptr) { status = "Table already exists."; return; }

        vector<string> cols;
        string current;
        string all = string(newCols) + ",";
        for (char c : all) {
            if (c != ',') { current += c; continue; }
            string col = trim(current);
            current = "";
            if (!validName(col, err)) { status = "Column: " + err; return; }
            for (const string& e : cols)
                if (e == col) { status = "Duplicate column name: " + col; return; }
            cols.push_back(col);
        }
        if (cols.empty()) { status = "A table needs at least one column."; return; }

        if (db.createTable(name, cols)) {
            history.add("Created table " + name);
            status = "Table " + name + " created.";
            selected = name;
            newName[0] = '\0';
            newCols[0] = '\0';
        }
    }

    // ---------------- right side: records ----------------
    void drawRight() {
        Table* t = selected.empty() ? nullptr : db.getTable(selected);
        if (t == nullptr) {
            ImGui::Text("Select or create a table on the left.");
            return;
        }
        if (fieldsFor != selected) { resetFields(t); fieldsFor = selected; }
        vector<string>& cols = t->getColumns();

        ImGui::Text("Table: %s", t->getName().c_str());
        ImGui::Separator();

        // ----- input form -----
        ImGui::InputText((cols[0] + "##key").c_str(), keyBuf, sizeof(keyBuf),
            ImGuiInputTextFlags_CharsDecimal);
        for (size_t i = 0; i < valBufs.size(); i++)
            ImGui::InputText((cols[i + 1] + "##v" + to_string(i)).c_str(),
                valBufs[i].data(), valBufs[i].size());

        if (ImGui::Button("Insert")) doInsert(t);
        ImGui::SameLine();
        if (ImGui::Button("Update")) doUpdate(t);
        ImGui::SameLine();
        if (ImGui::Button("Delete")) doDelete(t);
        ImGui::SameLine();
        if (ImGui::Button("Undo delete")) doUndo(t);
        ImGui::SameLine();
        if (ImGui::Button("Find by key")) doFind(t);
        ImGui::SameLine();
        if (ImGui::Button("Clear form")) { string keep = selected; resetFields(t); }

        ImGui::Separator();

        // ----- sort and filter -----
                // ----- sort and filter -----
        ImGui::AlignTextToFramePadding();
        ImGui::Text("Sort by:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(140);
        if (ImGui::BeginCombo("##sortcol", cols[sortCol].c_str())) {
            for (int i = 0; i < (int)cols.size(); i++) {
                bool s = (i == sortCol);
                if (ImGui::Selectable(cols[i].c_str(), s)) sortCol = i;
            }
            ImGui::EndCombo();
        }
        if (cols.size() > 1) {
            ImGui::SameLine();
            ImGui::Text("   Filter column:");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(140);
            const char* label = (filterCol == 0) ? "(no filter)" : cols[filterCol].c_str();
            if (ImGui::BeginCombo("##filtercol", label)) {
                if (ImGui::Selectable("(no filter)", filterCol == 0)) filterCol = 0;
                for (int i = 1; i < (int)cols.size(); i++)
                    if (ImGui::Selectable(cols[i].c_str(), filterCol == i)) filterCol = i;
                ImGui::EndCombo();
            }
            ImGui::SameLine();
            ImGui::Text("contains:");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(180);
            ImGui::InputTextWithHint("##filter", "type text to search...", filterText, sizeof(filterText));
        }

        // ----- the grid -----
        vector<Record> rows = t->getRecords();
        Sorter::sortByColumn(rows, sortCol);   // merge sort

        if (ImGui::BeginTable("grid", (int)cols.size(),
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
            ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable)) {
            ImGui::TableSetupScrollFreeze(0, 1);
            for (const string& c : cols) ImGui::TableSetupColumn(c.c_str());
            ImGui::TableHeadersRow();

            string needle = filterText;
            for (Record& r : rows) {
                if (filterCol > 0 && !needle.empty()) {
                    if (r.values[filterCol - 1].find(needle) == string::npos) continue;
                }
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                string label = to_string(r.id) + "##row" + to_string(r.id);
                if (ImGui::Selectable(label.c_str(), selectedKey == r.id,
                    ImGuiSelectableFlags_SpanAllColumns))
                    loadForm(r);
                for (size_t i = 0; i < r.values.size(); i++) {
                    ImGui::TableSetColumnIndex((int)i + 1);
                    ImGui::TextUnformatted(r.values[i].c_str());
                }
            }
            ImGui::EndTable();
        }
    }

    void doInsert(Table* t) {
        int key;
        vector<string> vals;
        if (!readKey(key) || !readValues(t, vals)) return;
        if (t->searchById(key) != nullptr) { status = "That key already exists."; return; }
        Record r;
        r.id = key;
        r.values = vals;
        if (t->insertRecord(r)) {
            history.add("Inserted record " + to_string(key) + " into " + t->getName());
            status = "Record inserted.";
            selectedKey = key;
        }
    }

    void doUpdate(Table* t) {
        int key;
        vector<string> vals;
        if (!readKey(key) || !readValues(t, vals)) return;
        if (t->searchById(key) == nullptr) { status = "Record not found."; return; }
        if (t->updateRecord(key, vals)) {
            history.add("Updated record " + to_string(key) + " in " + t->getName());
            status = "Record updated.";
        }
    }

    void doDelete(Table* t) {
        int key;
        if (!readKey(key)) return;
        if (t->deleteRecord(key)) {
            history.add("Deleted record " + to_string(key) + " from " + t->getName());
            status = "Record deleted. Use Undo delete to bring it back.";
            selectedKey = -1;
        }
        else status = "Record not found.";
    }

    void doUndo(Table* t) {
        if (t->undoDelete()) {
            history.add("Undid last delete in " + t->getName());
            status = "Last deleted record restored.";
        }
        else status = "Nothing to undo.";
    }

    void doFind(Table* t) {
        int key;
        if (!readKey(key)) return;
        Record* r = t->searchById(key);   // AVL tree search
        if (r != nullptr) { loadForm(*r); status = "Found, loaded into the form."; }
        else status = "Record not found.";
    }

    void draw() {
        ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->WorkPos);
        ImGui::SetNextWindowSize(vp->WorkSize);
        ImGui::Begin("MiniDB", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoSavedSettings);

        float footer = ImGui::GetFrameHeightWithSpacing() + 4;
        ImGui::BeginChild("left", ImVec2(300, -footer), true);
        drawLeft();
        ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("right", ImVec2(0, -footer), true);
        drawRight();
        ImGui::EndChild();

        ImGui::Separator();
        ImGui::Text("%s", status.c_str());
        ImGui::End();
    }
};

// ---------------------------------------------------------------
//  Entry point
// ---------------------------------------------------------------
int main() {
    ImGui_ImplWin32_EnableDpiAwareness();

    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0, 0, GetModuleHandle(nullptr),
        nullptr, nullptr, nullptr, nullptr, L"MiniDBWindow", nullptr };
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowW(wc.lpszClassName, L"MiniDB", WS_OVERLAPPEDWINDOW,
        100, 100, 1200, 720, nullptr, nullptr, wc.hInstance, nullptr);

    if (!CreateDevice(hwnd)) {
        MessageBoxW(nullptr, L"Could not start DirectX 11.", L"MiniDB", MB_OK);
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }
    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;   // do not create imgui.ini
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_device, g_context);

    App app;
    FileHandler::loadAll(app.db);

    bool done = false;
    while (!done) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT) done = true;
        }
        if (done) break;

        if (g_resizeW != 0 && g_resizeH != 0) {
            CleanupRTV();
            g_swap->ResizeBuffers(0, g_resizeW, g_resizeH, DXGI_FORMAT_UNKNOWN, 0);
            g_resizeW = g_resizeH = 0;
            CreateRTV();
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        app.draw();
        ImGui::Render();

        const float clear[4] = { 0.10f, 0.10f, 0.12f, 1.0f };
        g_context->OMSetRenderTargets(1, &g_rtv, nullptr);
        g_context->ClearRenderTargetView(g_rtv, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_swap->Present(1, 0);
    }

    FileHandler::saveAll(app.db);   // save on exit, like the console version

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupRTV();
    if (g_swap) g_swap->Release();
    if (g_context) g_context->Release();
    if (g_device) g_device->Release();
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return 0;
}