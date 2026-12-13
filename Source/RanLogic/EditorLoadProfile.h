#pragma once

// Editor entry points opt in. Games and servers keep All.
namespace EditorLoad
{
    enum Profile { All, ItemEdit, SkillEdit, MobNpcEdit, GenItemTool, QuestEdit, NpcAction, LevelEdit, Deferred, GMCharEdit };
    enum Data { Items = 1, Skills = 2, Crows = 4, CharacterDefinitions = 8, Quests = 16, NpcTalk = 32 };
}
