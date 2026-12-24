# Felicity Inverter Monitoring

Firmware para ESP-01 / ESP8266 que consulta o inversor Felicity IVEM3024 pela porta RS232 (com conversor MAX3232) e envia o resultado ao Firebase Realtime Database.

## Primeira etapa

- Configuração de Wi-Fi com WiFiManager.
- Portal de configuração com SSID **AP-IVEM3024**.
- Leitura Modbus RTU do registrador de identificação do inversor (função 03, endereço 0xF801).
- Validação do CRC da resposta.
- Autenticação Firebase Authentication por e-mail e senha.
- Envio autenticado do modelo para `/devices/{DEVICE_ID}/inverter/model.json`.
- Nova leitura periódica a cada 5 minutos.
- ArduinoOTA habilitado após conectar ao Wi-Fi.

A resposta esperada para o IVEM3024 é `01 03 02 02 04 B8 E7`. O valor `0x0204` (decimal 516) identifica o modelo IVEM3024.

## Hardware e ligação

Use um conversor **MAX3232** alimentado em 3,3 V. Não ligue os sinais RS232 diretamente ao ESP-01.

| MAX3232 (lado TTL) | ESP-01 |
|---|---|
| TXD | RX / GPIO3 |
| RXD | TX / GPIO1 |
| GND | GND |
| VCC | 3V3 |

No conector RJ45 do inversor, conforme a pinagem identificada nos testes: pino 1 = TX do inversor, pino 2 = RX do inversor e pino 4 ou 8 = GND. **Não conecte o pino 3 (+12 V) ao MAX3232 ou ao ESP-01.**

A UART do ESP-01 é usada exclusivamente para Modbus em 2400 baud, 8N1. O firmware não usa `Serial.print()` ou `Serial.println()`, pois isso enviaria texto ao inversor e corromperia a comunicação. Durante a gravação do firmware, desconecte o conversor serial se ele interferir no boot/programação. Mensagens de boot da UART podem aparecer antes da inicialização do firmware; a consulta Modbus só começa depois do setup.

## Configuração

1. Instale as bibliotecas:
   - ESP8266 board package (Arduino IDE / Boards Manager).
   - WiFiManager (tzapu).
2. Copie `config.example.h` para `config.h`.
3. Preencha API Key do Firebase, o mesmo e-mail e senha de autenticação usados pelo ESP8266 no projeto Monitoramento, e o UUID deste dispositivo.
4. Não envie `config.h` ao GitHub: ele está no `.gitignore`.
5. Renomeie a pasta clonada para `felicity_inverter_monitoring` (sem hífens), abra `felicity_inverter_monitoring.ino`, selecione a placa ESP-01 / ESP8266 compatível e grave.

O Firebase Realtime Database configurado no exemplo usa o projeto já utilizado pelo Monitoramento. Confira se a API Key e as credenciais correspondem ao mesmo projeto Firebase.

## Funcionamento

Ao iniciar, o ESP conecta à última rede salva. Se não conseguir conectar, o WiFiManager abre o portal **AP-IVEM3024** para configurar a rede Wi-Fi. Depois, o firmware consulta o modelo do inversor e grava um objeto JSON com o código, nome, status e horário da última leitura.

O envio usa Firebase Authentication (ID token) e renova o token quando necessário. As regras atuais do Solar Monitor autorizam escrita em `monitoramento-energia`, `active-power` e `power-history`, mas ainda não em `inverter`. Para este firmware, acrescente dentro de `devices/$deviceId` a regra abaixo e publique as regras no RTDB:\n\n```json\n\"inverter\": {\n  \".write\": \"auth != null && root.child('device-writers').child(auth.uid).child($deviceId).val() === true\"\n}\n```\n\nAlém disso, o UID da conta Firebase usada pelo ESP precisa estar autorizado em `device-writers/{UID}/{DEVICE_ID}: true`. As regras de leitura do usuário continuam dependendo de `user-device-access`.

## Estrutura enviada ao Firebase

Caminho: `devices/{DEVICE_ID}/inverter/model`

```json
{
  "model": "IVEM3024",
  "model_code": 516,
  "model_hex": "0x0204",
  "status": "online",
  "last_update": 1798123456
}
```

O timestamp é Unix em segundos, obtido por NTP. Se o relógio ainda não estiver sincronizado, `last_update` será 0.

## Observações

- Esta versão implementa somente a identificação do modelo. Ainda não lê tensão, corrente ou potência.
- Não implementa escrita de registradores do inversor.
- O CRC Modbus é validado antes de aceitar a resposta.
- O uso de `client.setInsecure()` mantém o mesmo comportamento de transporte HTTPS do firmware de referência; para produção, recomenda-se validar o certificado TLS.
