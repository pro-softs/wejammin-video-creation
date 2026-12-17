#ifndef NativeLib_hpp
#define NativeLib_hpp

#include <stdio.h>
#include <string>
#include "Juce/DemoAudioEngine.h"

class NativeLib
{
public:
  std::string nativeTest(std::string originalText);
  void initialize(double sR);
private:
  DemoAudioEngine* audioEngine = nullptr;
};

#endif /* NativeLib_hpp */
