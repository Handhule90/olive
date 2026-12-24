#include "ttsengine.h"

#include <windows.h>
#include <sapi.h>

namespace olive {

namespace {

// SPDFID_WaveFormatEx, declared here so we don't need sphelper.h
const GUID kWaveFormat = {0xC31ADBAE, 0x527F, 0x4ff5, {0xA2, 0x30, 0xF6, 0x2B, 0xB6, 0x1F, 0xF7, 0x0C}};

bool Setup(ISpVoice *voice, const std::wstring &id, int rate, int volume)
{
  ISpObjectToken *token = nullptr;
  if (FAILED(CoCreateInstance(CLSID_SpObjectToken, nullptr, CLSCTX_ALL, IID_ISpObjectToken,
                              reinterpret_cast<void**>(&token)))) {
    return false;
  }

  bool ok = SUCCEEDED(token->SetId(nullptr, id.c_str(), FALSE))
      && SUCCEEDED(voice->SetVoice(token))
      && SUCCEEDED(voice->SetRate(rate))
      && SUCCEEDED(voice->SetVolume(static_cast<USHORT>(volume)));

  token->Release();
  return ok;
}

ISpVoice *CreateVoice()
{
  ISpVoice *v = nullptr;
  CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_ALL, IID_ISpVoice, reinterpret_cast<void**>(&v));
  return v;
}

}

TTSEngine::TTSEngine() :
  preview_(nullptr)
{
  com_ = SUCCEEDED(CoInitialize(nullptr));
}

TTSEngine::~TTSEngine()
{
  Stop();
  if (preview_) preview_->Release();
  if (com_) CoUninitialize();
}

std::vector<TTSEngine::Voice> TTSEngine::Voices()
{
  std::vector<Voice> list;

  ISpObjectTokenCategory *category = nullptr;
  if (FAILED(CoCreateInstance(CLSID_SpObjectTokenCategory, nullptr, CLSCTX_ALL, IID_ISpObjectTokenCategory,
                              reinterpret_cast<void**>(&category)))) {
    return list;
  }

  IEnumSpObjectTokens *tokens = nullptr;
  if (SUCCEEDED(category->SetId(SPCAT_VOICES, FALSE))
      && SUCCEEDED(category->EnumTokens(nullptr, nullptr, &tokens))) {
    ISpObjectToken *token = nullptr;
    while (tokens->Next(1, &token, nullptr) == S_OK) {
      LPWSTR id = nullptr;
      LPWSTR name = nullptr;
      if (SUCCEEDED(token->GetId(&id)) && SUCCEEDED(token->GetStringValue(nullptr, &name))) {
        list.push_back({id, name});
      }
      CoTaskMemFree(id);
      CoTaskMemFree(name);
      token->Release();
    }
    tokens->Release();
  }

  category->Release();
  return list;
}

bool TTSEngine::Preview(const std::wstring &text, const std::wstring &voice, int rate, int volume)
{
  if (!preview_) preview_ = CreateVoice();

  return preview_ && Setup(preview_, voice, rate, volume)
      && SUCCEEDED(preview_->Speak(text.c_str(), SPF_ASYNC | SPF_PURGEBEFORESPEAK | SPF_IS_NOT_XML, nullptr));
}

void TTSEngine::Stop()
{
  if (preview_) preview_->Speak(nullptr, SPF_PURGEBEFORESPEAK, nullptr);
}

bool TTSEngine::SaveWav(const std::wstring &text, const std::wstring &voice, int rate, int volume, const std::wstring &path)
{
  ISpVoice *v = CreateVoice();
  ISpStream *stream = nullptr;
  bool ok = false;

  // 44.1 kHz, 16-bit, mono
  WAVEFORMATEX format = {WAVE_FORMAT_PCM, 1, 44100, 88200, 2, 16, 0};

  if (v && SUCCEEDED(CoCreateInstance(CLSID_SpStream, nullptr, CLSCTX_ALL, IID_ISpStream,
                                      reinterpret_cast<void**>(&stream)))
      && SUCCEEDED(stream->BindToFile(path.c_str(), SPFM_CREATE_ALWAYS, &kWaveFormat, &format, 0))) {
    ok = Setup(v, voice, rate, volume)
        && SUCCEEDED(v->SetOutput(stream, TRUE))
        && SUCCEEDED(v->Speak(text.c_str(), SPF_IS_NOT_XML, nullptr));
    ok = SUCCEEDED(stream->Close()) && ok;
  }

  if (stream) stream->Release();
  if (v) v->Release();
  return ok;
}

}
