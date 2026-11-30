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

#include <array>
#include <cstdint>
#include <limits>
#include <span>

#include "gtest/gtest.h"
#include "lib/file_size_update.h"

TEST(FileSizeUpdate, EncodesValuesInPortableNetworkOrder)
{
  const libbareos::FileSizeUpdate update{0x01020304, 0x05060708};
  const std::array<std::uint8_t, libbareos::kFileSizeUpdateEncodedSize>
      expected{0, 0, 0, 0, 1, 2, 3, 4, 0, 0, 0, 0, 5, 6, 7, 8};

  EXPECT_EQ(libbareos::EncodeFileSizeUpdate(update), expected);
}

TEST(FileSizeUpdate, EncodeDecodeRoundTrip)
{
  const libbareos::FileSizeUpdate update{
      std::numeric_limits<std::size_t>::max(), 5};
  const auto encoded = libbareos::EncodeFileSizeUpdate(update);

  const auto decoded = libbareos::DecodeFileSizeUpdate(encoded);

  ASSERT_TRUE(decoded.has_value());
  EXPECT_EQ(decoded->bytes_read, update.bytes_read);
  EXPECT_EQ(decoded->actual_size, update.actual_size);
}

TEST(FileSizeUpdate, RejectsInvalidPayloadLength)
{
  const std::array<std::uint8_t, 1> marker{'d'};

  EXPECT_FALSE(libbareos::DecodeFileSizeUpdate(marker).has_value());
}

TEST(FileSizeUpdate, RejectsValuesNotRepresentableAsSizeT)
{
  if constexpr (sizeof(std::size_t) < sizeof(std::uint64_t)) {
    std::array<std::uint8_t, libbareos::kFileSizeUpdateEncodedSize> encoded{};
    encoded[0] = 0xff;

    EXPECT_FALSE(libbareos::DecodeFileSizeUpdate(encoded).has_value());
  }
}

TEST(FileSizeUpdate, RoundsFileSizeUpToStatBlocks)
{
  EXPECT_EQ(libbareos::FileSizeToBlocks(0), 0);
  EXPECT_EQ(libbareos::FileSizeToBlocks(1), 1);
  EXPECT_EQ(libbareos::FileSizeToBlocks(512), 1);
  EXPECT_EQ(libbareos::FileSizeToBlocks(513), 2);
  EXPECT_EQ(
      libbareos::FileSizeToBlocks(std::numeric_limits<std::uint64_t>::max()),
      std::numeric_limits<std::uint64_t>::max() / 512 + 1);
}
