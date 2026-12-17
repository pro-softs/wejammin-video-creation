#include "NativeLib.hpp"

std::string NativeLib::nativeTest(std::string originalText)
{
  return originalText + " " + originalText;
}

void NativeLib::initialize(double sR)
{
  audioEngine = new DemoAudioEngine();
  audioEngine->initialize(sR);
}
