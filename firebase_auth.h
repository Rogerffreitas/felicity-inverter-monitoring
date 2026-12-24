#ifndef FIREBASE_AUTH_H
#define FIREBASE_AUTH_H

#include <Arduino.h>

bool firebaseLogin();
bool firebaseEnsureToken();
const String& firebaseGetIdToken();
void firebaseInvalidateIdToken();

#endif
