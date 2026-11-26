#pragma once
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <SFML/Graphics.hpp>
#include <filesystem>
#include <fstream>
#pragma comment(lib,"Comdlg32.lib")
inline void chooseColor(HWND owner,sf::Color& color) {
    static COLORREF custom[16]{};
    CHOOSECOLORW dialog{sizeof(dialog)};
    dialog.hwndOwner=owner; dialog.lpCustColors=custom;
    dialog.rgbResult=RGB(color.r,color.g,color.b); dialog.Flags=CC_FULLOPEN|CC_RGBINIT;
    if(ChooseColorW(&dialog)) color={GetRValue(dialog.rgbResult),GetGValue(dialog.rgbResult),GetBValue(dialog.rgbResult)};
}
inline void choosePhoto(HWND owner,sf::Texture& texture) {
    wchar_t path[32768]{};
    OPENFILENAMEW dialog{sizeof(dialog)};
    dialog.hwndOwner=owner;dialog.lpstrFile=path;dialog.nMaxFile=32768;
    dialog.lpstrFilter=L"Фото (PNG, JPG, BMP)\0*.png;*.jpg;*.jpeg;*.bmp\0\0";
    dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
    if(!GetOpenFileNameW(&dialog))return;
    std::ifstream file(std::filesystem::path(path),std::ios::binary);
    std::vector<char> bytes{std::istreambuf_iterator<char>(file),{}};
    sf::Texture loaded;
    if(bytes.empty() || !loaded.loadFromMemory(bytes.data(),bytes.size())){
        MessageBoxW(owner,L"Не удалось открыть изображение.",L"Материал",MB_OK); return;
    }
    loaded.setSmooth(true);texture.swap(loaded);
}
