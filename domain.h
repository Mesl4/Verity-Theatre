#ifndef DOMAIN_H
#define DOMAIN_H

// Значения предметной области, которые встречаются и в коде, и в SQL.
namespace dom {

inline constexpr const char *DateFmt = "yyyy-MM-dd";
inline constexpr const char *TimeFmt = "HH:mm";

inline constexpr const char *StateFree = "свободен";
inline constexpr const char *StateUsed = "Используется";
inline constexpr const char *StateRepair = "в ремонте";
inline constexpr const char *StateWrittenOff = "списан";

inline constexpr const char *StatusReading = "читка";
inline constexpr const char *StatusRehearsal = "репетиции";
inline constexpr const char *StatusReady = "готов к сдаче";
inline constexpr const char *StatusRepertoire = "в репертуаре";

inline constexpr const char *CastMain = "Основной";
inline constexpr const char *CastReserve = "Запасной";

inline constexpr const char *RoleTypeMain = "Основная";
inline constexpr const char *RoleTypeDouble = "Дублер";

inline constexpr const char *HallMain = "Основной";
inline constexpr const char *HallChamber = "Камерный";
inline constexpr const char *HallColumn = "Колонный";

} // namespace dom

#endif // DOMAIN_H
