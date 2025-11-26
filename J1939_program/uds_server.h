// Arquivo: uds_server.h
#ifndef UDS_SERVER_H
#define UDS_SERVER_H

#include <stdint.h>
#include <stddef.h>

// --- 1. CONSTANTES E LIMITES ---
#define DM1_MAX_DTC_COUNT 5

// --- 2. DEFINIÇÕES DE PGNs J1939 ---
#define PGN_DM1_BROADCAST             0xFECA    // 65226 (Active DTCs)
#define PGN_DM2_PREVIOUSLY_ACTIVE     0xFECB    // 65227 (Stored DTCs)
#define PGN_DM3_CLEAR_RESET           0xFEC8    // 65224 (Clear/Reset)
#define PGN_TRANSPORT_REQUEST         0xEA00    // 59904 (Requisição)
#define PGN_TRANSPORT_CMDT            0xEC00    // 60416 (Dados P2P - UDS)
#define PGN_TRANSPORT_BAM             0xEB00    // 60160 (Broadcast)
#define PGN_ACKNOWLEDGEMENT           0xE800    // 59392 (ACK)

// --- 3. ESTRUTURAS ---

// Dados do Freeze Frame (Snapshot do momento da falha)
typedef struct {
    uint16_t engine_speed_rpm;   // SPN 190
    uint8_t engine_load_percent; // SPN 513
    uint16_t coolant_temp_C;     // SPN 110
    uint16_t vehicle_speed_kmh;  // SPN 84
} FreezeFrameData;

// Estrutura completa de uma falha para exibição
typedef struct {
    uint32_t spn;
    uint8_t fmi;
    uint8_t is_active;
    FreezeFrameData ff_data; // Guarda os dados do momento exato da falha
} DisplayDTC;

// --- 4. VARIÁVEIS GLOBAIS (EXTERNAS) ---
// Elas são definidas no .c, mas visíveis para quem incluir este .h
extern uint16_t current_engine_speed;
extern uint8_t current_engine_load;
extern uint16_t current_coolant_temp;
extern uint16_t current_vehicle_speed;

// --- 5. FUNÇÕES (PROTÓTIPOS) ---

// Lógica de Falhas
void add_active_fault(uint32_t spn, uint8_t fmi);
void inject_random_fault(); 
void handle_dm3_clear();
void get_active_dtcs(DisplayDTC **dtcs_out, int *count_out);

// Atualização de Dados (Input do Usuário)
void set_current_data(uint16_t speed, uint8_t load, uint16_t temp, uint16_t v_speed);

// Comunicação J1939
void broadcast_dm1_message(); // Sem argumentos
void handle_uds_pdu(uint32_t PGN, const uint8_t *request_data, size_t len, uint8_t SA_client);

#endif // UDS_SERVER_H