// Arquivo: j1939_driver.h
#ifndef J1939_DRIVER_H
#define J1939_DRIVER_H

#include <stdint.h>
#include <windows.h> 

// Renomeamos para J1939_RawMessage para evitar conflito com TPCANMsg do PCANBasic.h
// Esta estrutura é segura para uso interno no nosso driver.
typedef struct {
    uint32_t ID;      // Identificador (PGN + Source Address + Priority)
    uint8_t  MSGTYPE; // Tipo (Standard/Extended)
    uint8_t  LEN;     // Comprimento (0-8)
    uint8_t  DATA[8]; // Payload
} J1939_RawMessage;

// Inicializa o hardware (retorna 0 em sucesso)
int initialize_can_hardware(void);

// Lê uma mensagem (retorna 1 se leu, 0 se vazio)
int read_can_message(J1939_RawMessage *msg);

#endif // J1939_DRIVER_H