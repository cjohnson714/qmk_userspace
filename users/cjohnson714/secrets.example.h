// Text you type often that should stay out of git. To use it:
//   1. Copy this file to secrets.h in the same folder (secrets.h is in .gitignore, so it is never committed).
//   2. Fill in your own values below. The Window layer types SECRET_EMAIL (hold Tab, then the bottom
//      row under your right pinky).
// For the GitHub build, add a repository secret named SECRET_EMAIL (Settings > Secrets and variables >
// Actions); the workflow writes secrets.h from it before compiling. Without either, the key types nothing.
#pragma once
#define SECRET_EMAIL "you@example.com"
