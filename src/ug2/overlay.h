#ifndef UG2_OVERLAY_H_
#define UG2_OVERLAY_H_

// The overlay: while one mod folder is on, game reads and mod settings come from its stamped files first. Shared by
// the game and the launcher.

#include "overlay_folder.h"
#include <map>
#include <string>

namespace ug2 { namespace overlay {

// Picks the switched-on mod folder, if any; repeatable.
void start(const std::string& gameFolder);
bool active();
const Status& current();
// Each served file's lower-case relative path to its host path.
std::map<std::string, std::string> hostFiles();
// The mod's copy when served, else the game folder's.
std::string path(const std::string& gameFolder, const std::string& relative);
// Records a served file's new size in the stamp.
bool restamp(const std::string& hostPath);

}}

#endif /* !UG2_OVERLAY_H_ */
