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

#include <mir_test_framework/unlink_wrapper.h>
#include <mir_test_framework/interposer_helper.h>

#include <boost/throw_exception.hpp>
#include <dlfcn.h>

namespace mtf = mir_test_framework;

namespace
{
using UnlinkInterposer = mtf::InterposerHandlers<int, char const*>;
}

mtf::UnlinkHandlerHandle mtf::add_unlink_handler(UnlinkHandler handler)
{
    return UnlinkInterposer::add(std::move(handler));
}

int unlink(char const* path)
{
    if (auto val = UnlinkInterposer::run(path))
    {
        return *val;
    }

    static int (*real_unlink)(char const*);
    if (!real_unlink)
    {
        *(void **)(&real_unlink) = dlsym(RTLD_NEXT, "unlink");
    }

    if (!real_unlink)
    {
        using namespace std::literals::string_literals;
        BOOST_THROW_EXCEPTION((std::runtime_error{"Failed to find unlink() symbol: "s + dlerror()}));
    }
    return (*real_unlink)(path);
}
