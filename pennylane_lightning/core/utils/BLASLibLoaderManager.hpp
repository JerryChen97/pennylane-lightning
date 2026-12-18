// Copyright 2018-2024 Xanadu Quantum Technologies Inc.

// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at

//     http://www.apache.org/licenses/LICENSE-2.0

// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

/**
 * @file
 * BLAS Lib dynamic loader manager.
 */
#pragma once

#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>

/// @cond DEV
#ifndef SCIPY_OPENBLAS32_LIB
#define SCIPY_OPENBLAS32_LIB ""
#endif
/// @endcond

#include "SharedLibLoader.hpp"

namespace Pennylane::Util {
/**
 * @brief BLAS Lib dynamic loader manager.
 *
 * This class is a singleton that manages the dynamic loading of BLAS libraries.
 * It will search for the BLAS libraries in the given path, or in the RPATH
 * - The path provided by the SCIPY_OPENBLAS32_LIB macro.
 * - On Windows, which has no RPATH, in the scipy-openblas32 package next to
 *   the package of the library or Python extension that loads it.
 */
class BLASLibLoaderManager final {
  private:
#ifdef __APPLE__
    const std::string blas_lib_name_ = "libscipy_openblas.dylib";
#elif defined(_MSC_VER)
    // scipy-openblas32 >= 0.3.34.481.4 dropped the "lib" prefix on Windows
    const std::string blas_lib_name_ = "scipy_openblas.dll";
    const std::string blas_lib_name_legacy_ = "libscipy_openblas.dll";
#else
    const std::string blas_lib_name_ = "libscipy_openblas.so";
#endif

    std::shared_ptr<SharedLibLoader> blasLib_;

#ifdef _MSC_VER
    /**
     * @brief Find the BLAS library where the RPATH of Linux and macOS builds
     * points ($ORIGIN/../scipy_openblas32/lib): in the scipy-openblas32
     * package next to the package of the module (DLL or Python extension)
     * that contains this code.
     *
     * @return The path to the library, or an empty path if it is not there.
     */
    [[nodiscard]] auto findPackagedBLASLib() const -> std::filesystem::path {
        static const char anchor = 0;
        HMODULE module = nullptr;
        if (!GetModuleHandleExW(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                    GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(&anchor), &module)) {
            return {};
        }
        std::wstring modulePath(MAX_PATH, L'\0');
        DWORD length = 0;
        while ((length = GetModuleFileNameW(
                    module, modulePath.data(),
                    static_cast<DWORD>(modulePath.size()))) ==
               modulePath.size()) {
            modulePath.resize(2 * modulePath.size());
        }
        if (length == 0) {
            return {};
        }
        modulePath.resize(length);

        const auto scipyLibsPath =
            std::filesystem::path(modulePath).parent_path().parent_path() /
            "scipy_openblas32" / "lib";
        for (const auto &name : {blas_lib_name_, blas_lib_name_legacy_}) {
            std::error_code error;
            if (std::filesystem::exists(scipyLibsPath / name, error)) {
                return scipyLibsPath / name;
            }
        }
        return {};
    }
#endif

    /**
     * @brief BLASLibLoaderManager.
     */
    explicit BLASLibLoaderManager() {
        std::string libPathStr;
        if (std::filesystem::exists(SCIPY_OPENBLAS32_LIB)) {
            std::filesystem::path scipyLibsPath(SCIPY_OPENBLAS32_LIB);
            auto libPath = scipyLibsPath / blas_lib_name_.c_str();
#ifdef _MSC_VER
            if (!std::filesystem::exists(libPath)) {
                libPath = scipyLibsPath / blas_lib_name_legacy_.c_str();
            }
#endif
            libPathStr = libPath.string(); // For static lib search
        } else {
            // LCOV_EXCL_START
            libPathStr = blas_lib_name_; // For RPATH search from shared lib
#ifdef _MSC_VER
            if (const auto libPath = findPackagedBLASLib(); !libPath.empty()) {
                libPathStr = libPath.string();
            }
#endif
            // LCOV_EXCL_STOP
        }

        blasLib_ = std::make_shared<SharedLibLoader>(libPathStr);
    }

  public:
    BLASLibLoaderManager(BLASLibLoaderManager &&) = delete;
    BLASLibLoaderManager(const BLASLibLoaderManager &) = delete;
    BLASLibLoaderManager &operator=(const BLASLibLoaderManager &) = delete;
    BLASLibLoaderManager operator=(const BLASLibLoaderManager &&) = delete;

    static auto getInstance() -> BLASLibLoaderManager & {
        static BLASLibLoaderManager instance;
        return instance;
    }

    ~BLASLibLoaderManager() = default;

    /**
     * @brief Get the BLAS library.
     *
     * @return SharedLibLoader* The BLAS library.
     */
    auto getBLASLib() -> SharedLibLoader * { return blasLib_.get(); }
};
} // namespace Pennylane::Util
