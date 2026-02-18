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

#include <mir_test_framework/close_wrapper.h>
#include <mir_test_framework/interposer_helper.h>

#include <boost/throw_exception.hpp>
#include <dlfcn.h>

namespace mtf = mir_test_framework;

namespace
{
using CloseInterposer = mtf::InterposerHandlers<int, int>;
}

mtf::CloseHandlerHandle mtf::add_close_handler(CloseHandler handler)
{
    return CloseInterposer::add(std::move(handler));
}

int close(int fd)
{
    if (auto val = CloseInterposer::run(fd))
    {
        return *val;
    }

    static int (*real_close)(int);
    if (!real_close)
    {
        *(void **)(&real_close) = dlsym(RTLD_NEXT, "close");
    }

    if (!real_close)
    {
        using namespace std::literals::string_literals;
        BOOST_THROW_EXCEPTION((std::runtime_error{"Failed to find close() symbol: "s + dlerror()}));
    }
    return (*real_close)(fd);
}
