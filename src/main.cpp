#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <qpdf/QPDF.hh>
#include <qpdf/QPDFPageDocumentHelper.hh>
#include <qpdf/QPDFWriter.hh>
#include <algorithm>
#include <cstdlib>
#include <exception>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr int ID_PICK = 1001;
constexpr int ID_EXPORT = 1002;
constexpr int ID_FROM = 1003;
constexpr int ID_TO = 1004;
constexpr int ID_FILE = 1005;
constexpr int ID_STATUS = 1006;

HWND g_fileLabel{}, g_fromEdit{}, g_toEdit{}, g_exportButton{}, g_status{};
std::wstring g_inputPath;

std::string toUtf8(const std::wstring& value) {
    if (value.empty()) return {};
    int size = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (size <= 1) return {};
    std::string result(static_cast<size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, result.data(), size, nullptr, nullptr);
    result.pop_back();
    return result;
}

void setStatus(const wchar_t* text) {
    SetWindowTextW(g_status, text);
}

bool choosePdf(HWND owner, bool save, std::wstring& path) {
    wchar_t buffer[32768]{};
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = owner;
    dialog.lpstrFile = buffer;
    dialog.nMaxFile = static_cast<DWORD>(std::size(buffer));
    dialog.lpstrFilter = L"PDF files (*.pdf)\0*.pdf\0All files (*.*)\0*.*\0";
    dialog.nFilterIndex = 1;
    dialog.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (save) {
        dialog.Flags |= OFN_OVERWRITEPROMPT;
        dialog.lpstrDefExt = L"pdf";
        if (!GetSaveFileNameW(&dialog)) return false;
    } else {
        dialog.Flags |= OFN_FILEMUSTEXIST;
        if (!GetOpenFileNameW(&dialog)) return false;
    }
    path = buffer;
    return true;
}

bool readPageNumber(HWND edit, unsigned int& value) {
    wchar_t buffer[32]{};
    GetWindowTextW(edit, buffer, static_cast<int>(std::size(buffer)));
    wchar_t* end = nullptr;
    unsigned long parsed = wcstoul(buffer, &end, 10);
    if (end == buffer || *end != L'\0' || parsed == 0 || parsed > 1000000) return false;
    value = static_cast<unsigned int>(parsed);
    return true;
}

void exportPages(HWND owner) {
    unsigned int first{}, last{};
    if (!readPageNumber(g_fromEdit, first) || !readPageNumber(g_toEdit, last) || first > last) {
        MessageBoxW(owner, L"Enter a valid page range. Page numbers start at 1, and the first page must not exceed the last.", L"Invalid page range", MB_ICONWARNING | MB_OK);
        return;
    }

    std::wstring outputPath;
    if (!choosePdf(owner, true, outputPath)) return;

    EnableWindow(g_exportButton, FALSE);
    setStatus(L"Processing PDF...");
    try {
        QPDF input;
        const std::string inputUtf8 = toUtf8(g_inputPath);
        const std::string outputUtf8 = toUtf8(outputPath);
        input.processFile(inputUtf8.c_str());

        QPDFPageDocumentHelper inputPages(input);
        auto pages = inputPages.getAllPages();
        if (last > pages.size()) {
            throw std::runtime_error("The ending page is beyond the number of pages in this PDF.");
        }

        QPDF output;
        output.emptyPDF();
        QPDFPageDocumentHelper outputPages(output);
        for (unsigned int page = first; page <= last; ++page) {
            outputPages.addPage(pages.at(page - 1), false);
        }

        QPDFWriter writer(output, outputUtf8.c_str());
        writer.write();

        const std::wstring message = L"Export complete. Saved " + std::to_wstring(last - first + 1) + L" page(s).";
        setStatus(message.c_str());
        MessageBoxW(owner, message.c_str(), L"Page Slicer", MB_ICONINFORMATION | MB_OK);
    } catch (const std::exception& error) {
        const std::string detail = error.what();
        int chars = MultiByteToWideChar(CP_UTF8, 0, detail.c_str(), -1, nullptr, 0);
        std::wstring wide(static_cast<size_t>(std::max(chars, 1)), L'\0');
        if (chars > 1) MultiByteToWideChar(CP_UTF8, 0, detail.c_str(), -1, wide.data(), chars);
        MessageBoxW(owner, wide.c_str(), L"Could not export PDF", MB_ICONERROR | MB_OK);
        setStatus(L"Export failed.");
    }
    EnableWindow(g_exportButton, TRUE);
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE: {
        HFONT font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        auto make = [&](DWORD ex, const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id) {
            HWND control = CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
            SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
            return control;
        };

        make(0, L"STATIC", L"PDF file", 0, 20, 20, 90, 24, 0);
        g_fileLabel = make(WS_EX_CLIENTEDGE, L"EDIT", L"No PDF selected", ES_READONLY | ES_AUTOHSCROLL, 20, 45, 390, 28, ID_FILE);
        make(0, L"BUTTON", L"Browse...", BS_PUSHBUTTON, 420, 44, 105, 30, ID_PICK);
        make(0, L"STATIC", L"From page", 0, 20, 95, 90, 24, 0);
        g_fromEdit = make(WS_EX_CLIENTEDGE, L"EDIT", L"1", ES_NUMBER | ES_AUTOHSCROLL, 110, 91, 80, 28, ID_FROM);
        make(0, L"STATIC", L"To page", 0, 220, 95, 70, 24, 0);
        g_toEdit = make(WS_EX_CLIENTEDGE, L"EDIT", L"1", ES_NUMBER | ES_AUTOHSCROLL, 290, 91, 80, 28, ID_TO);
        g_exportButton = make(0, L"BUTTON", L"Export selected pages", BS_PUSHBUTTON, 20, 145, 505, 38, ID_EXPORT);
        g_status = make(0, L"STATIC", L"Choose a PDF to get started. Page numbers are 1-based.", 0, 20, 198, 505, 24, ID_STATUS);
        EnableWindow(g_exportButton, FALSE);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == ID_PICK) {
            std::wstring path;
            if (choosePdf(hwnd, false, path)) {
                g_inputPath = path;
                SetWindowTextW(g_fileLabel, path.c_str());
                EnableWindow(g_exportButton, TRUE);
                setStatus(L"Ready. Enter the page range you want to extract.");
            }
            return 0;
        }
        if (LOWORD(wParam) == ID_EXPORT) {
            exportPages(hwnd);
            return 0;
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    const wchar_t CLASS_NAME[] = L"PageSlicerWindow";
    WNDCLASSEXW wc{sizeof(wc)};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = CLASS_NAME;
    if (!RegisterClassExW(&wc)) return 1;

    HWND hwnd = CreateWindowExW(0, CLASS_NAME, L"Page Slicer", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 565, 275, nullptr, nullptr, instance, nullptr);
    if (!hwnd) return 1;
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}
