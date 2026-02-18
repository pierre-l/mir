/*
 * Copyright © Canonical Ltd.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 or 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <mir/anonymous_shm_file.h>

#include <mir_test_framework/memfd_create_wrapper.h>
#include <mir_test_framework/open_wrapper.h>
#include <mir_test_framework/unlink_wrapper.h>
#include <mir_test_framework/close_wrapper.h>

#include <gtest/gtest.h>
#include <fcntl.h>
#include <cstring>

TEST(AnonymousShmFile, is_created)
{
    size_t const file_size{100};

    mir::AnonymousShmFile shm_file{file_size};

    EXPECT_GE(shm_file.fd(), 0);
}

TEST(AnonymousShmFile, has_correct_size)
{
    size_t const file_size{100};

    mir::AnonymousShmFile shm_file{file_size};

    struct stat stat{};
    fstat(shm_file.fd(), &stat);

    EXPECT_EQ(static_cast<off_t>(file_size), stat.st_size);
}

TEST(AnonymousShmFile, writing_to_base_ptr_writes_to_file)
{
    size_t const file_size{100};

    mir::AnonymousShmFile shm_file{file_size};

    auto base_ptr = reinterpret_cast<uint8_t*>(shm_file.base_ptr());

    for (size_t i = 0; i < file_size; i++)
    {
        base_ptr[i] = i;
    }

    std::vector<unsigned char> buffer(file_size);

    EXPECT_EQ(static_cast<ssize_t>(file_size),
              read(shm_file.fd(), buffer.data(), file_size));

    for (size_t i = 0; i < file_size; i++)
    {
        EXPECT_EQ(base_ptr[i], buffer[i]) << "i=" << i;
    }
}

namespace mtf = mir_test_framework;

TEST(AnonymousShmFile, exception_reports_unlink_errno_not_close_errno)
{
    // Force the mkostemp fallback path
    auto memfd_handler = mtf::add_memfd_create_handler(
        [](char const*, unsigned int) -> std::optional<int>
        {
            errno = ENOSYS;
            return -1;
        });

    auto open_handler = mtf::add_open_handler(
        [](char const*, int flags, std::optional<mode_t>) -> std::optional<int>
        {
            if (flags & O_TMPFILE)
            {
                errno = EISDIR;
                return -1;
            }
            return {};
        });

    // Make close() clobber errno — the fix should prevent this from leaking
    // into the exception
    auto close_handler = mtf::add_close_handler(
        [](int) -> std::optional<int>
        {
            errno = EIO;
            return 0;
        });

    auto unlink_handler = mtf::add_unlink_handler(
        [](char const* path) -> std::optional<int>
        {
            if (std::strncmp(path, "/dev/shm/mir-buffer-", 20) == 0)
            {
                errno = EPERM;
                return -1;
            }
            return {};
        });

    try
    {
        mir::AnonymousShmFile shm{100};
        FAIL() << "Expected std::system_error";
    }
    catch (std::system_error const& e)
    {
        EXPECT_EQ(e.code().value(), EPERM);
    }
}
