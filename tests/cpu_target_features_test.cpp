/*
 * Copyright (C) 2024 The Android Open Source Project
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

#include <err.h>
#include <gtest/gtest.h>
#include <stdio.h>
#include <optional>
#include <string>
#include <unordered_map>

namespace {
std::unordered_map<std::string, std::optional<std::string>> splitString(const std::string& in) {
  std::unordered_map<std::string, std::optional<std::string>> out;
  std::string next_line;
  std::basic_stringstream stream{in};
  while (std::getline(stream, next_line, '\n')) {
    const auto split_pos = next_line.find("=");
    if (split_pos == std::string::npos) {
      // Not defined.
      const auto define_end_pos = next_line.find(" ");
      if (define_end_pos == std::string::npos) {
        // Broken define, skip.
        continue;
      }
      out[next_line.substr(0, define_end_pos)] = std::nullopt;
      continue;
    }
    out[next_line.substr(0, split_pos)] = next_line.substr(split_pos + 1, std::string::npos);
  }
  return out;
}

std::optional<std::unordered_map<std::string, std::optional<std::string>>>
parseTargetFeatureOutput() {
  auto* pipe = popen("cpu-target-features", "r");
  if (!pipe) {
    err(1, "failed to popen cpu-target-features")
  }
  std::string combined_text;
  const std::size_t buf_size = 256;
  char buf[buf_size];
  while (std::size_t count = fread(buf, 1, buf_size, pipe)) {
    combined_text.append(buf, count);
    if (count < buf_size) {
      break;
    }
  }
  if (ferror(pipe)) {
    err(1, "error reading data from cpu-target-features process pipe");
  }
  pclose(pipe);
  if (errno) {
    err(1, "failed to close cpu-target-features process pipe");
  }
  return {splitString(combined_text)};
}

void displayTargetFeatures(
    const std::unordered_map<std::string, std::optional<std::string>>& defines) {
  for (const auto& it : defines) {
    printf("compiler target feature: %s=%s\n", it.first.c_str(),
           it.second.value_or(std::string("(UNDEFINED)")).c_str());
  }
}

void expectTargetFeatures(const std::span<std::pair<const char*, const char*>> key_values) {
  auto parsed_result = parseTargetFeatureOutput();
  EXPECT_TRUE(parsed_result.has_value()) << "Could not parse CPU target features.";
  displayTargetFeatures(parsed_result.value());
  for (auto&& [k, v] : key_values) {
    if (parsed_result.value()[k].has_value()) {
      EXPECT_STREQ(parsed_result.value()[k].value().c_str(), v)
          << "Compiler define value mismatch for " << k;
    } else {
      ADD_FAILURE() << "No compiler define found for " << k << ", but it was required.";
    }
  }
}
}  // namespace

TEST(cpu_target_features, has_expected_x86_compiler_values) {
#if defined(__x86_64__) || defined(__i386__)
  std::vector<std::pair<const char*, const char*>> defines{{"__AES__", "1"}, {"__CRC32__", "1"}};
  expectTargetFeatures(defines);
#else
  GTEST_SKIP() << "Not targeting an x86 architecture.";
#endif
}

TEST(cpu_target_features, has_expected_aarch64_compiler_values) {
#if defined(__aarch64__)
  auto parsed_result = parseTargetFeatureOutput();
  EXPECT_TRUE(parsed_result.has_value()) << "Could not parse CPU target features.";
  displayTargetFeatures(parsed_result.value());
  EXPECT_STREQ(parsed_result.value()["__ARM_FEATURE_AES"].value().c_str(), "1");
  EXPECT_STREQ(parsed_result.value()["__ARM_FEATURE_CRC32"].value().c_str(), "1");
#else
  GTEST_SKIP() << "Not targeting an aarch64 architecture.";
#endif
}

TEST(cpu_target_features, has_expected_arm_compiler_values) {
#if defined(__arm__)
  auto parsed_result = parseTargetFeatureOutput();
  EXPECT_TRUE(parsed_result.has_value()) << "Could not parse CPU target features.";
  displayTargetFeatures(parsed_result.value());
  EXPECT_STREQ(parsed_result.value()["__ARM_FEATURE_AES"].value().c_str(), "1");
  EXPECT_STREQ(parsed_result.value()["__ARM_FEATURE_CRC32"].value().c_str(), "1");
#else
  GTEST_SKIP() << "Not targeting an arm architecture.";
#endif
}
