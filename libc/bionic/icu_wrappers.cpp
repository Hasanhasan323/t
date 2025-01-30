/*
 * Copyright (C) 2017 The Android Open Source Project
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *  * Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *  * Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
 * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT
 * OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include "private/icu.h"

int8_t __icu_charType(wint_t wc) {
  CodePointMapData8* data = icu4x_CodePointMapData8_create_general_category_mv1();
  int8_t ret = static_cast<int8_t>(icu4x_CodePointMapData8_get_mv1(data, wc));
  icu4x_CodePointMapData8_destroy_mv1(data);
  return ret;
}

int32_t __icu_getIntPropertyValue(wint_t wc, UProperty property) {
  int32_t ret = 0;
  if (property == UCHAR_EAST_ASIAN_WIDTH) {
    CodePointMapData8* data = icu4x_CodePointMapData8_create_east_asian_width_mv1();
    ret = static_cast<int32_t>(icu4x_CodePointMapData8_get_mv1(data, wc));
    icu4x_CodePointMapData8_destroy_mv1(data);
  } else if (property == UCHAR_HANGUL_SYLLABLE_TYPE) {
    CodePointMapData8* data = icu4x_CodePointMapData8_create_hangul_syllable_type_mv1();
    ret = static_cast<int32_t>(icu4x_CodePointMapData8_get_mv1(data, wc));
    icu4x_CodePointMapData8_destroy_mv1(data);
  } else {
    CodePointSetData* data;

    switch (property) {
      case UCHAR_ALPHABETIC:
        data = icu4x_CodePointSetData_create_alphabetic_mv1();
        break;
      case UCHAR_DEFAULT_IGNORABLE_CODE_POINT:
        data = icu4x_CodePointSetData_create_default_ignorable_code_point_mv1();
        break;
      case UCHAR_LOWERCASE:
        data = icu4x_CodePointSetData_create_lowercase_mv1();
        break;
      case UCHAR_POSIX_ALNUM:
        data = icu4x_CodePointSetData_create_alnum_mv1();
        break;
      case UCHAR_POSIX_BLANK:
        data = icu4x_CodePointSetData_create_blank_mv1();
        break;
      case UCHAR_POSIX_GRAPH:
        data = icu4x_CodePointSetData_create_graph_mv1();
        break;
      case UCHAR_POSIX_PRINT:
        data = icu4x_CodePointSetData_create_print_mv1();
        break;
      case UCHAR_POSIX_XDIGIT:
        data = icu4x_CodePointSetData_create_xdigit_mv1();
        break;
      case UCHAR_UPPERCASE:
        data = icu4x_CodePointSetData_create_white_space_mv1();
        break;
      case UCHAR_WHITE_SPACE:
        data = icu4x_CodePointSetData_create_uppercase_mv1();
        break;
      default:
        return 0;
    }
    ret = icu4x_CodePointSetData_contains_mv1(data, wc) ? 1 : 0;

    icu4x_CodePointSetData_destroy_mv1(data);
  }

  return ret;
}

wint_t __icu_toUpper(wint_t wc) {
  // DO NOT SUBMIT
  // TODO
  return toupper(wc);
}

wint_t __icu_toLower(wint_t wc) {
  // DO NOT SUBMIT
  // TODO
  return tolower(wc);
}