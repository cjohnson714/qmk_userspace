// Text you type often that should stay out of git. To use it:
//   1. Copy this file to secrets.h in the same folder (secrets.h is in .gitignore, so it is never committed).
//   2. Fill in your own values below. The Window layer types SECRET_EMAIL (hold Tab, then the bottom
//      row under your right pinky), and Shift + that key types SECRET_EMAIL_ALT.
// Only a local build reads secrets.h. Without it (the GitHub build), both keys type just "@gmail.com",
// so a downloaded release never holds anyone's address.
#pragma once
#define SECRET_EMAIL "you@example.com"
#define SECRET_EMAIL_ALT ""  // Shift + the email key types this one (empty: same as above)
