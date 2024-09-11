/*
 * Copyright (C) 2013 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <sys/auxv.h>

#include <errno.h>
#include <gtest/gtest.h>
#include <stdio.h>
#include <sys/cdefs.h>
#include <sys/utsname.h>
#include <optional>
#include <string>
#include <vector>

#include "utils.h"

namespace {
std::vector<std::string> splitString(std::string in) {
  std::vector<std::string> out;
  std::string next_line;
  std::basic_stringstream stream{in};
  while (std::getline(stream, next_line, '\n')) {
    out.push_back(next_line);
  }
  return out;
}

std::optional<std::vector<std::string>> parseTargetFeatureOutput() {
  auto* pipe = popen("cpu-target-features", "r");
  const std::size_t buf_size = 256;
  char buf[buf_size];
  std::string combined_text;
  if (!pipe) {
    return {};
  }
  while (std::size_t count = fread(buf, 1, buf_size, pipe)) {
    combined_text.append(buf, count);
    if (count < buf_size) {
      break;
    }
  }
  return {splitString(combined_text)};
}
}  // namespace

TEST(cpu_target_features, expected_x86_64_values) {
  auto parsed_result = parseTargetFeatureOutput();
  if (parsed_result.has_value()) {
    for (auto it : parsed_result.value()) {
      printf("Parsed line: %s", it.c_str());
    }
  }
  ASSERT_EQ("", parsed_result.value()[0]);
}
