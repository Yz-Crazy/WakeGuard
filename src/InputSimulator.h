#pragma once

#include <QtGlobal>

struct InputBatch {
    int dx = 0;
    int dy = 0;
    int wheel = 0;
    int key = 0;
};

namespace InputSimulator {
bool send(const InputBatch &batch, quint32 tick);
}
