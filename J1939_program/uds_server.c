// Arquivo: uds_server.c
#include "uds_server.h"
#include <stdio.h>
#include <string.h>

// Variáveis globais
uint16_t current_engine_speed = 800; // Valor inicial
uint8_t current_engine_load = 32;
uint16_t current_coolant_temp = 85; 
uint16_t current_vehicle_speed = 0;

typedef struct {
    uint32_t SPN : 19;          
    uint8_t FMI : 5;            
    uint8_t OC : 7;             
    uint8_t SPN_CM : 1;         
    FreezeFrameData ff_data; 
} J1939_DTC_Record;

J1939_DTC_Record active_fault_list[DM1_MAX_DTC_COUNT];
int active_fault_count = 0;
J1939_DTC_Record stored_fault_list[10];
int stored_fault_count = 0;
static uint32_t next_spn = 200; 

// --- FUNÇÕES DE DADOS ---
void set_current_data(uint16_t speed, uint8_t load, uint16_t temp, uint16_t v_speed) {
    current_engine_speed = speed;
    current_engine_load = load;
    current_coolant_temp = temp;
    current_vehicle_speed = v_speed;
    printf(">> ECU: Dados Atualizados -> RPM: %u, Load: %u%%, Temp: %uC, Speed: %u km/h\n", 
           speed, load, temp, v_speed);
}

FreezeFrameData collect_freeze_frame() {
    FreezeFrameData ff;
    ff.engine_speed_rpm = current_engine_speed;
    ff.engine_load_percent = current_engine_load;
    ff.coolant_temp_C = current_coolant_temp;
    ff.vehicle_speed_kmh = current_vehicle_speed;
    return ff;
}

// --- FUNÇÕES DE FALHAS ---
void add_active_fault(uint32_t spn, uint8_t fmi) {
    if (active_fault_count < DM1_MAX_DTC_COUNT) {
        FreezeFrameData ff_collected = collect_freeze_frame(); 
        active_fault_list[active_fault_count].SPN = spn;
        active_fault_list[active_fault_count].FMI = fmi;
        active_fault_list[active_fault_count].OC = 1;
        active_fault_list[active_fault_count].SPN_CM = 0;
        active_fault_list[active_fault_count].ff_data = ff_collected; 
        active_fault_count++;
        printf(">> ECU: Falha Adicionada (SPN: %u). FF Capturado.\n", spn);
    }
}

void inject_random_fault() {
    uint32_t new_spn = next_spn++;
    uint8_t new_fmi = (uint8_t)(next_spn % 7) + 1; 
    add_active_fault(new_spn, new_fmi);
}

void handle_dm3_clear() {
    active_fault_count = 0;
    printf(">> ECU: Falhas Limpas.\n");
}

void get_active_dtcs(DisplayDTC **dtcs_out, int *count_out) {
    static DisplayDTC display_list[DM1_MAX_DTC_COUNT];
    for (int i = 0; i < active_fault_count; i++) {
        display_list[i].spn = active_fault_list[i].SPN;
        display_list[i].fmi = active_fault_list[i].FMI;
        display_list[i].is_active = 1;
        display_list[i].ff_data = active_fault_list[i].ff_data;
    }
    *dtcs_out = display_list;
    *count_out = active_fault_count;
}

// --- COMUNICAÇÃO ---
void broadcast_dm1_message() {
    printf("[J1939 TX] DM1 (PGN 0x%X) | Falhas: %d | RPM: %u\n", 
           PGN_DM1_BROADCAST, active_fault_count, current_engine_speed);
}

void handle_uds_pdu(uint32_t PGN, const uint8_t *request_data, size_t len, uint8_t SA_client) {
    if (PGN == PGN_TRANSPORT_CMDT) { 
        printf("[J1939 RX] UDS Request recebido.\n");
    }
}