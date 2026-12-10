// A Day at Novidia - a study game for the CIS*4300 HCI final exam.
#include "game.h"
#include <cstdio>
#include <cstring>

int main(int argc, char** argv) {
  bool validate = false;
  for (int i = 1; i < argc; i++) if (!strcmp(argv[i], "--validate")) validate = true;
  bool ok = LoadAll();
  if (validate) {
    if (!ok) { printf("%s\n", db.error.c_str()); return 2; }
    return ValidateAndReport() ? 1 : 0;
  }
  if (ok) save.Load();
  return App::Run(argc, argv, [ok]() -> Scene* { return ok ? MakeTitle() : MakeError(db.error); });
}
