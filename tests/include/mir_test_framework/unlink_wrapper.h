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
#ifndef MIR_TEST_FRAMEWORK_UNLINK_WRAPPER_H_
#define MIR_TEST_FRAMEWORK_UNLINK_WRAPPER_H_

#include <functional>
#include <memory>
#include <optional>

namespace mir_test_framework
{
using UnlinkHandlerHandle = std::unique_ptr<void, void(*)(void*)>;
using UnlinkHandler =
    std::function<std::optional<int>(char const* path)>;
/**
 * Add a function to the unlink() interposer.
 *
 * When code calls ::unlink() the test framework first checks against all of the registered
 * handlers, returning the value from the first handler to return an occupied optional<int>
 *
 * \note    The new handler is added to the \em start of the handler chain; it will be called
 *          before any existing handler on unlink().
 *
 * \param handler [in]  Handler to call when unlink() is called. The handler should return an
 *                      occupied optional<int> only when it wants to claim this invocation.
 * \return  An opaque handle to this instance of the handler. Dropping the handle unregisters the
 *          unlink() handler.
 */
UnlinkHandlerHandle add_unlink_handler(UnlinkHandler handler);
}

#endif //MIR_TEST_FRAMEWORK_UNLINK_WRAPPER_H_
