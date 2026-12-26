#pragma once

namespace DeathOfSkills::DeathDefiance
{
// registers with Death Defiance System at the configured priority; call at kDataLoaded, once every plugin has loaded
void Register();

// true once registering has failed, so deaths stay vanilla; false before it is tried
bool Failed();

// the priority in use, which only a restart changes; nullopt until registered
std::optional<std::int32_t> Priority();
} // namespace DeathOfSkills::DeathDefiance
