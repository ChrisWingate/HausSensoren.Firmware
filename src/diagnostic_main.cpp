#include <Arduino.h>

#include <stdint.h>

namespace
{
constexpr unsigned long RS485_BAUD_RATE = 9600;
constexpr int RS485_RX_PIN = 6;
constexpr int RS485_TX_PIN = 5;
constexpr int RS485_DIRECTION_PIN = 3;

constexpr size_t LINE_BUFFER_SIZE = 1024;
constexpr uint8_t RESPONSE[] = {'D', 'I', 'A', 'G', '-', 'O', 'K', '\n'};

uint8_t lineBuffer[LINE_BUFFER_SIZE];
size_t lineLength = 0;
bool lineOverflow = false;

void logReceivedLine()
{
    Serial.print("RX len=");
    Serial.print(lineLength);
    Serial.print(" hex=");

    for (size_t i = 0; i < lineLength; ++i)
    {
        if (i > 0)
            Serial.print(' ');

        if (lineBuffer[i] < 0x10)
            Serial.print('0');
        Serial.print(lineBuffer[i], HEX);
    }

    if (lineOverflow)
        Serial.print(" !overflow");
    Serial.println();
}

void sendDiagOk()
{
    digitalWrite(RS485_DIRECTION_PIN, HIGH);
    Serial1.write(RESPONSE, sizeof(RESPONSE));
    Serial1.flush();
    delayMicroseconds(200);
    digitalWrite(RS485_DIRECTION_PIN, LOW);
}

void processCompleteLine()
{
    logReceivedLine();
    sendDiagOk();
    lineLength = 0;
    lineOverflow = false;
}
}

void setup()
{
    Serial.begin(115200);

    pinMode(RS485_DIRECTION_PIN, OUTPUT);
    digitalWrite(RS485_DIRECTION_PIN, LOW);

    Serial1.begin(
        RS485_BAUD_RATE,
        SERIAL_8N1,
        RS485_RX_PIN,
        RS485_TX_PIN);

    Serial.println("RS485 diagnostic firmware ready");
}

void loop()
{
    while (Serial1.available() > 0)
    {
        const uint8_t byte = static_cast<uint8_t>(Serial1.read());

        if (byte == '\n')
        {
            if (lineLength > 0 && lineBuffer[lineLength - 1] == '\r')
                --lineLength;
            processCompleteLine();
        }
        else if (byte == '\r')
        {
            processCompleteLine();

            while (Serial1.available() > 0)
            {
                if (Serial1.peek() == '\n')
                {
                    Serial1.read();
                    break;
                }
                break;
            }
        }
        else if (lineLength < LINE_BUFFER_SIZE)
        {
            lineBuffer[lineLength++] = byte;
        }
        else
        {
            lineOverflow = true;
        }
    }
}
