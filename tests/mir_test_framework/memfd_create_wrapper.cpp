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

#include <mir_test_framework/memfd_create_wrapper.h>
#include <mir_test_framework/interposer_helper.h>

#include <boost/throw_exception.hpp>
#include <dlfcn.h>

namespace mtf = mir_test_framework;

namespace
{
using MemfdCreateInterposer = mtf::InterposerHandlers<int, char const*, unsigned int>;
}

mtf::MemfdCreateHandlerHandle mtf::add_memfd_create_handler(MemfdCreateHandler handler)
{
    return MemfdCreateInterposer::add(std::move(handler));
}

extern "C" int memfd_create(char const* name, unsigned int flags)
{
    if (auto val = MemfdCreateInterposer::run(name, flags))
    {
        return *val;
    }

    static int (*real_memfd_create)(char const*, unsigned int);
    if (!real_memfd_create)
    {
        *(void **)(&real_memfd_create) = dlsym(RTLD_NEXT, "memfd_create");
    }

    if (!real_memfd_create)
    {
        using namespace std::literals::string_literals;
        BOOST_THROW_EXCEPTION((std::runtime_error{"Failed to find memfd_create() symbol: "s + dlerror()}));
    }
    return (*real_memfd_create)(name, flags);
}
