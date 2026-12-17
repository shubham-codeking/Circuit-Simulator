#ifndef MENUS_H
#define MENUS_H

#include <string>

int mainMenu();
int saveMenu();
int resistanceMenu();
int circuitSolverMenu(const std::string& circuitName, bool isSolved);
int queryMenu();

#endif