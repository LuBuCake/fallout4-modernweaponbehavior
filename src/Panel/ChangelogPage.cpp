/*
    This file is part of Modern Weapon Behavior.
    Modern Weapon Behavior is free software: you can redistribute it
    and/or modify it under the terms of the GNU General Public License
    as published by the Free Software Foundation, either version 3 of
    the License, or (at your option) any later version.
    Modern Weapon Behavior is distributed in the hope that it will
    be useful, but WITHOUT ANY WARRANTY; without even the implied
    warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
    See the GNU General Public License for more details.
    You should have received a copy of the GNU General Public License
    along with Modern Weapon Behavior. If not, see <https://www.gnu.org/licenses/>.
*/

#include "ChangelogText.h"
#include "Common.h"

#include <DearModdingUI/UI.h>

namespace Panel
{
    void DrawChangelog(dmui::Client& Client)
    {
        (void)Client.DrawSectionHeader(Tr("Page_Changelog", "Changelog").c_str());

        std::string_view Current;
        bool             Open = false;
        std::int32_t     Index = 0;

        for (const auto& Entry : ChangelogText::Entries)
        {
            if (Entry.Version != Current)
            {
                Current = Entry.Version;
                dmui::ui::PushID(Index);
                Open = dmui::ui::CollapsingHeader(std::string{ Current }.c_str(), Index == 0 ? dmui::ui::TreeNodeFlags::kDefaultOpen : dmui::ui::TreeNodeFlags::kNone);
                dmui::ui::PopID();
                ++Index;
            }

            if (Open)
                (void)Client.DrawBulletText(std::string{ Entry.Change }.c_str());
        }
    }
}
