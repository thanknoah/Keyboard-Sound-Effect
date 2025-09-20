#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#undef _CRT_SECURE_NO_WARNINGS
#pragma warning(default: 4996) 

#include <iostream>
#include <vector>
#include <map>
#include <Windows.h>
#include <filesystem>
#include <shlwapi.h>

std::map<const char*, std::vector<uint8_t>> data;
HHOOK globalKeyboardDetector;

LRESULT CALLBACK keyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode == HC_ACTION)
    {
        KBDLLHOOKSTRUCT* kbStruct = (KBDLLHOOKSTRUCT*)lParam;
        if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN)
        {
            char key = MapVirtualKey(kbStruct->vkCode, MAPVK_VK_TO_CHAR);
            if (key == '0')
            {
                if (kbStruct->vkCode == 0x20)
                {

                }
            }
        }
    }
}

BOOL WINAPI unhook(DWORD fdwCtrlType)
{
    UnhookWindowsHookEx(globalKeyboardDetector);
    return false;
}

void errCode(const char* errMsg)
{
    DWORD lastErr = GetLastError();
    std::cerr << errMsg << lastErr;
    if (globalKeyboardDetector != NULL)
        UnhookWindowsHookEx(globalKeyboardDetector);

    std::string x;
    std::cin >> x;

    exit(1);
}

void loadData()
{
    if (!std::filesystem::exists(std::filesystem::current_path() / "sounds"))
        errCode("Error identifying sounds folder, please reinstall application. ERROR CODE: ");

    for (const auto& fileName : std::filesystem::directory_iterator(std::filesystem::current_path() / "sounds"))
    {
        std::filesystem::path filePath = fileName.path();
        std::string filePathStr = filePath.string();
        const char* filePathStrFormatted = filePathStr.c_str(); 
        
        FILE* file = fopen(filePathStrFormatted, "rb");
        if (file != NULL)
        {
            fseek(file, 0, SEEK_END);
            size_t fileSize = ftell(file);
            rewind(file);

            const char* fileName = PathFindFileNameA(filePathStrFormatted);

            std::vector<uint8_t> BUFFER(fileSize);
            fread(BUFFER.data(), 1, BUFFER.size(), file);
            fclose(file);

            data.emplace(fileName, std::move(BUFFER));
        }
        else
        {
            errCode("Error opening file, please reinstall application, contact devs, or run as administrator. ERROR CODE: ");
        }
    }
}


void runAudio()
{
    for (auto it = data.begin(); it != data.end(); ++it)
    {
        ma_result result;
        ma_decoder decoder;
        result = ma_decoder_init_memory(it->second.data(), it->second.size(), NULL, &decoder);
        if (result != MA_SUCCESS) {
            std::cerr << "Failed to init decoder\n";
            return;
        }

        ma_device_config config = ma_device_config_init(ma_device_type_playback);
        config.playback.format = decoder.outputFormat;
        config.playback.channels = decoder.outputChannels;
        config.sampleRate = decoder.outputSampleRate;
        config.dataCallback = [](ma_device* device, void* output, const void* input, ma_uint32 frameCount) {
            ma_decoder* decoder = (ma_decoder*)device->pUserData;
            ma_decoder_read_pcm_frames(decoder, output, frameCount, NULL);
            (void)input;
        };
        config.pUserData = &decoder;

        ma_device device;
        if (ma_device_init(NULL, &config, &device) != MA_SUCCESS) {
            std::cerr << "Failed to open playback device\n";
            ma_decoder_uninit(&decoder);
            return;
        }

        ma_device_start(&device);
        std::cout << "Playing MP3...\nPress Enter to quit\n";
        getchar();

        ma_device_uninit(&device);
        ma_decoder_uninit(&decoder);

        return;
    }
}


int main()
{
    try {
        SetConsoleCtrlHandler(unhook, TRUE);
        loadData();
        globalKeyboardDetector = SetWindowsHookEx(WH_KEYBOARD_LL, keyboardProc, NULL, 0);
        if (globalKeyboardDetector == NULL)
            errCode("Error establishing windows hook. ERROR CODE: ");

        MSG message;
        while (GetMessage(&message, NULL, 0, 0))
        {
            TranslateMessage(&message);
            DispatchMessage(&message);
        }
    }
    catch (...)
    {
        errCode("There was an unexpected error, sorry for the crash. ERROR CODE: ");
    }
}
