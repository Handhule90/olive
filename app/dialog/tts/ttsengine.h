#ifndef TTSENGINE_H
#define TTSENGINE_H

#include <string>
#include <vector>

struct ISpVoice;

namespace olive {

// Thin wrapper around Windows SAPI 5
class TTSEngine
{
public:
  TTSEngine();
  ~TTSEngine();

  struct Voice {
    std::wstring id;
    std::wstring name;
  };

  static std::vector<Voice> Voices();

  // rate: -10 to 10, volume: 0 to 100
  bool Preview(const std::wstring &text, const std::wstring &voice, int rate, int volume);
  bool SaveWav(const std::wstring &text, const std::wstring &voice, int rate, int volume, const std::wstring &path);
  void Stop();

private:
  ISpVoice *preview_;
  bool com_;

};

}

#endif // TTSENGINE_H
