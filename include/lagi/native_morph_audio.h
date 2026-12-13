#pragma once
#include <cstdint>

// Native game task -> worker event interface. Zero is an invalid owner.
std::uint32_t lagiBeginMorphSound();
void lagiTriggerMorphSound(std::uint32_t owner,int x,int y);
void lagiUpdateMorphSound(std::uint32_t owner,int x,int y);
void lagiReleaseMorphSound(std::uint32_t owner);
void lagiRestoreMorphSound(std::uint32_t owner);
