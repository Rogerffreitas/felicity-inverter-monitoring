#ifndef FIREBASE_H
#define FIREBASE_H

#include <Arduino.h>

int firebaseReq(const char* method, const char* path,
                const String& payload, String& resposta);

#endif
