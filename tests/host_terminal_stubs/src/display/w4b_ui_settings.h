#pragma once
#include <cstddef>
namespace W4BUI{extern bool memory,busy;inline bool resources(size_t,size_t,size_t=0){return memory;}inline bool radioBusy(){return busy;}}
