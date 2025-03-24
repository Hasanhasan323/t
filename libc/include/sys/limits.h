#pragma once

/**
 * @file sys/limits.h
 * @brief Historical synonym for `<limits.h>`.
 *
 * New code should use `<limits.h>` directly.
 */

#if __has_include_next(<limits.h>)
#include_next <limits.h>
#endif
