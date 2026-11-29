/* vim: set sw=4 sts=4 et foldmethod=syntax : */

/*
 * Copyright (c) 2026 Tom Briden
 *
 * This file is part of the Paludis package manager. Paludis is free software;
 * you can redistribute it and/or modify it under the terms of the GNU General
 * Public License version 2, as published by the Free Software Foundation.
 *
 * Paludis is distributed in the hope that it will be useful, but WITHOUT ANY
 * WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
 * details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program; if not, write to the Free Software Foundation, Inc., 59 Temple
 * Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include <paludis/resolver/job.hh>
#include <paludis/resolver/job_state.hh>
#include <paludis/resolver/job_requirements.hh>

#include <paludis/dep_spec.hh>
#include <paludis/partially_made_package_dep_spec.hh>

#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

#include <gtest/gtest.h>

using namespace paludis;
using namespace paludis::resolver;

/* cave execute-resolution sets a job's state from an Executor thread while
 * the main thread reads it in another job's can_run(). Without locking, this
 * aborts with "pure virtual method called" within a second or so. */
TEST(Job, ConcurrentStateAccess)
{
    FetchJob job(std::make_shared<JobRequirements>(), PackageDepSpec(make_package_dep_spec({ })), false);
    job.set_state(std::make_shared<JobPendingState>());

    std::atomic<bool> stop(false);
    std::atomic<long> reads(0);
    std::atomic<long> writes(0);

    std::thread writer([&] {
            while (! stop)
            {
                auto active(std::make_shared<JobActiveState>());
                job.set_state(active);
                job.set_state(active->failed());
                job.set_state(std::make_shared<JobPendingState>());
                ++writes;
            }
        });

    std::thread reader([&] {
            while (! stop)
            {
                bool done(job.state()->make_accept_returning(
                            [&] (const JobPendingState &)   { return false; },
                            [&] (const JobActiveState &)    { return false; },
                            [&] (const JobSucceededState &) { return true; },
                            [&] (const JobFailedState &)    { return true; },
                            [&] (const JobSkippedState &)   { return true; }
                            ));
                (void) done;
                ++reads;
            }
        });

    std::this_thread::sleep_for(std::chrono::seconds(2));
    stop = true;
    writer.join();
    reader.join();

    EXPECT_GT(reads, 0);
    EXPECT_GT(writes, 0);
}
