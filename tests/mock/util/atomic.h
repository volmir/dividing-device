#pragma once
#define ATOMIC_RESTORESTATE 0
#define ATOMIC_BLOCK(x) for (bool mockAtomicOnce = true; mockAtomicOnce; mockAtomicOnce = false)
