/*
   BAREOS® - Backup Archiving REcovery Open Sourced

   Copyright (C) 2026-2026 Bareos GmbH & Co. KG

   This program is Free Software; you can redistribute it and/or
   modify it under the terms of version three of the GNU Affero General Public
   License as published in the file LICENSE.

   This program is distributed in the hope that it will be useful, but
   WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
   Affero General Public License for more details.

   You should have received a copy of the GNU Affero General Public License
   along with this program; if not, write to the Free Software
   Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
   02110-1301, USA.
*/
#ifndef BAREOS_LIB_FILE_SIZE_UPDATE_H_
#define BAREOS_LIB_FILE_SIZE_UPDATE_H_

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>

#include "include/bc_types.h"
#include "lib/serial.h"

namespace libbareos {

struct FileSizeUpdate {
  std::size_t bytes_read{};
  std::size_t actual_size{};
};

inline constexpr std::size_t kFileSizeUpdateEncodedSize
    = 2 * sizeof(std::uint64_t);

inline constexpr std::uint64_t FileSizeToBlocks(std::uint64_t size)
{
  return size / 512 + (size % 512 != 0);
}

inline std::array<std::uint8_t, kFileSizeUpdateEncodedSize>
EncodeFileSizeUpdate(const FileSizeUpdate& update)
{
  static_assert(sizeof(std::size_t) <= sizeof(std::uint64_t));

  std::array<std::uint8_t, kFileSizeUpdateEncodedSize> encoded{};
  std::uint8_t* ptr = encoded.data();
  serial_uint64(&ptr, static_cast<std::uint64_t>(update.bytes_read));
  serial_uint64(&ptr, static_cast<std::uint64_t>(update.actual_size));
  return encoded;
}

inline std::optional<FileSizeUpdate> DecodeFileSizeUpdate(
    std::span<const std::uint8_t> encoded)
{
  if (encoded.size() != kFileSizeUpdateEncodedSize) { return std::nullopt; }

  std::array<std::uint8_t, kFileSizeUpdateEncodedSize> copy{};
  std::copy(encoded.begin(), encoded.end(), copy.begin());
  std::uint8_t* ptr = copy.data();
  const std::uint64_t bytes_read = unserial_uint64(&ptr);
  const std::uint64_t actual_size = unserial_uint64(&ptr);

  if (bytes_read > std::numeric_limits<std::size_t>::max()
      || actual_size > std::numeric_limits<std::size_t>::max()) {
    return std::nullopt;
  }

  return FileSizeUpdate{static_cast<std::size_t>(bytes_read),
                        static_cast<std::size_t>(actual_size)};
}

}  // namespace libbareos

#endif  // BAREOS_LIB_FILE_SIZE_UPDATE_H_
