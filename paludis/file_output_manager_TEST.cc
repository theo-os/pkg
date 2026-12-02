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

#include <paludis/file_output_manager.hh>

#include <paludis/util/fs_path.hh>
#include <paludis/util/map.hh>
#include <paludis/util/options.hh>
#include <paludis/util/stringify.hh>

#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

using namespace paludis;

namespace
{
    class CapturingOutputManager :
        public OutputManager
    {
        private:
            std::ostringstream _stream;
            std::vector<std::string> & _messages;

        public:
            explicit CapturingOutputManager(std::vector<std::string> & m) :
                _messages(m)
            {
            }

            std::ostream & stdout_stream() override { return _stream; }
            std::ostream & stderr_stream() override { return _stream; }
            void message(const MessageType, const std::string & s) override { _messages.push_back(s); }
            void flush() override { }
            bool want_to_flush() const override { return false; }
            void succeeded() override { }
            void ignore_succeeded() override { }
            void nothing_more_to_come() override { }
    };
}

TEST(FileOutputManager, SummaryFilenameIsNormalised)
{
    FSPath dir(FSPath::cwd() / "file_output_manager_TEST_dir");
    dir.mkdir(0755, { fspmkdo_ok_if_exists });

    const std::string raw_filename(stringify(dir) + "//test.out");
    const std::string clean_filename(stringify(dir / "test.out"));

    std::vector<std::string> messages;

    {
        auto key_func([&] (const std::string & k) -> std::string {
                if (k == "filename")
                    return raw_filename;
                if (k == "summary_output_manager")
                    return "capture";
                if (k == "summary_output_message")
                    return "Output log: %{filename}";
                return "";
                });

        auto create_child([&] (const std::string &) -> std::shared_ptr<OutputManager> {
                return std::make_shared<CapturingOutputManager>(messages);
                });

        auto replace_vars([] (const std::string & s,
                    const std::shared_ptr<const Map<std::string, std::string> > & extra) -> std::string {
                std::string result(s);
                auto v(extra->find("filename"));
                std::string::size_type p(result.find("%{filename}"));
                if (v != extra->end() && p != std::string::npos)
                    result.replace(p, std::string("%{filename}").length(), v->second);
                return result;
                });

        auto manager(FileOutputManager::factory_create(key_func, create_child, replace_vars));
        manager->stdout_stream() << "some output" << std::endl;
        manager->nothing_more_to_come();
    }

    ASSERT_EQ(1u, messages.size());
    EXPECT_EQ("Output log: " + clean_filename, messages.at(0));
}
