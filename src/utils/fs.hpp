/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#ifndef SRC_UTILS_READ_FILE_HPP_
#define SRC_UTILS_READ_FILE_HPP_

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <utility>
#include <vector>

#include "result.hpp"

namespace utils::fs {
enum class FileError {
    Unknown,
    DoesNotExist,
    EndOfFile,
};

template<class T>
using FSResult = utils::Result<T, FileError>;

enum FileMode {
    Read = 1 << 0,
    Write = 1 << 1,
    Binary = 1 << 2,
    ReadWrite = Read | Write,
    ReadBinary = Read | Binary,
    WriteBinary = Write | Binary,
    ReadWriteBinary = Read | Write | Binary,
};

constexpr FileMode
operator|(FileMode a, FileMode b) noexcept {
    return static_cast<FileMode>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b));
}

/**
 * @brief Object providing access to an open file.
 *
 */
class FileStream {
 public:
    FileStream() noexcept = default;
    FileStream(FileStream&) noexcept = delete;
    FileStream(FileStream&& o) : file(std::move(o.file)) { mode = std::move(o.mode); }
    ~FileStream() noexcept {
#ifdef _DEBUG
        printf("Running FileStream destructor\n");
#endif
        if (file != nullptr) fclose(file);
        file = nullptr;
    }

    /**
    * @brief Open a file in read-only mode.
    * 
    * @param file_path 
    * @return Result<Nothing, FileError> 
    */
    static FSResult<FileStream>
    open(const char* file_path) noexcept {
#ifdef _DEBUG
        printf("Opening file %s\n", file_path);
#endif
        FileStream f;
        f.file = fopen(file_path, "r");

        if (f.file == nullptr) return Err(FileError::Unknown);
        else return Ok(std::move(f));
    }

    /**
     * @brief Open a file in read-only binary mode.
     * 
     * @param file_path 
     * @return Result<Nothing, FileError> 
     */
    FSResult<utils::None>
    open_binary(const char* file_path) noexcept {
        file = fopen(file_path, "rb");

        if (file == nullptr) return Err<FileError>{FileError::Unknown};
        else return Ok<utils::None>{};
    }

    /**
    * @brief Open a file in write-only mode.
    * 
    * @param file_path 
    * @return Result<FileStream, FileError> 
    */
    FSResult<utils::None>
    create(const char* file_path) noexcept {
        file = fopen(file_path, "w");

        if (file == nullptr) return utils::Err<FileError>(FileError::Unknown);
        else return Ok<utils::None>{};
    }

    /**
    * @brief Open a file in write-only binary mode.
    * 
    * @param file_path 
    * @return Result<FileStream, FileError> 
    */
    FSResult<utils::None>
    create_binary(const char* file_path) noexcept {
        file = fopen(file_path, "wb");

        if (file == nullptr) return Err<FileError>(FileError::Unknown);
        else return Ok<utils::None>();
    }

    /**
     * @brief Read bytes to a buffer.
     * 
     * @param buf
     * @param bytes
     * @return FSResult<std::size_t> 
     */
    FSResult<std::size_t>
    read(void* buf, const std::size_t bytes) noexcept {
        std::size_t n_bytes = fread(buf, 1, bytes, file);
        if (feof(file)) return Err<FileError>{FileError::EndOfFile};
        if (ferror(file)) return Err<FileError>{FileError::Unknown};
        else return Ok(n_bytes);
    }

    /**
     * @brief Read bytes until end of file to a vector buffer.
     * 
     * @param buf
     * @return FSResult<std::size_t> 
     */
    FSResult<std::size_t>
    read_to_end(std::vector<uint8_t>& buf) noexcept {
        long pos = ftell(file);
        if (pos < 0L) return Err(FileError::Unknown);

        if (fseek(file, 0, SEEK_END) != 0) return Err(FileError::Unknown);
        long end_pos = ftell(file);
        if (end_pos < 0L) return Err(FileError::Unknown);

        buf.resize(end_pos - pos);
        if (fseek(file, pos, 0) != 0) return Err<FileError>{FileError::Unknown};
        std::size_t n_bytes = fread(buf.data(), buf.size(), 1, file);

        if (n_bytes < buf.size() && feof(file)) abort();
        if (ferror(file)) return Err<FileError>{FileError::Unknown};
        else return Ok(n_bytes);
    }

 private:
    FILE* file = nullptr;
    FileMode mode;
};
}  // namespace fs
#endif  // SRC_UTILS_READ_FILE_HPP_
