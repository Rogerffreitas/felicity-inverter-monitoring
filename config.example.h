#pragma once

// Copie este arquivo para config.h e preencha os valores.
// config.h esta no .gitignore e NAO deve ser enviado ao GitHub.

// Firebase Console > Configuracoes do projeto > Geral > Seus apps
#define FIREBASE_API_KEY "SUA_FIREBASE_WEB_API_KEY"
#define FIREBASE_HOST "ddsu666-default-rtdb.firebaseio.com"

// Reutilize as mesmas credenciais Firebase Authentication do projeto Monitoramento.
// Nao coloque credenciais reais neste arquivo de exemplo.
#define FIREBASE_USER_EMAIL "SEU_EMAIL_DO_MONITORAMENTO"
#define FIREBASE_USER_PASSWORD "SUA_SENHA_DO_MONITORAMENTO"

// UUID do dispositivo autorizado nas regras do RTDB / Solar Monitor.
#define DEVICE_ID "SUBSTITUA_PELO_UUID_DO_DISPOSITIVO"

// Modbus RTU do Felicity IVEM3024
#define INVERTER_SLAVE_ID 1
#define MODBUS_BAUD_RATE 2400

// Intervalo entre leituras e atualizacoes no Firebase (5 minutos).
#define READ_INTERVAL_MS 300000UL

// Fuso de Fortaleza / Brasil: UTC-3.
#define GMT_OFFSET_SECONDS (-3 * 60 * 60)
#define DAYLIGHT_OFFSET_SECONDS 0
