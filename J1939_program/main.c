// Arquivo: main.c
#include <gtk/gtk.h>
#include <stdio.h>
#include "uds_server.h"
#include "gui.h"
#include "j1939_driver.h"

// Configurações de Tempo
#define DM1_BROADCAST_INTERVAL_MS 1000 
#define POLL_INTERVAL_MS 10

// Variável estática para contar o tempo de broadcast do DM1
static int dm1_timer_counter = 0; 

// --- Callback do Timer (Executado a cada 10ms) ---
gboolean can_poll_callback(gpointer user_data) {
    // 1. Lógica do CAN Driver (Leitura de Quadros)
    J1939_RawMessage msg; 
    
    // Tenta ler mensagens do barramento (se houver hardware conectado)
    if (read_can_message(&msg)) {
        // Se receber algo, processa aqui (ex: Request PGN)
        // handle_uds_pdu(msg.ID, msg.DATA, ...);
        printf("[RX] ID: 0x%X\n", msg.ID);
    }

    // 2. Lógica do DM1 Periódico (Simulação de tempo)
    dm1_timer_counter += POLL_INTERVAL_MS;

    if (dm1_timer_counter >= DM1_BROADCAST_INTERVAL_MS) {
        // Envia o DM1 periódico
        broadcast_dm1_message(); 
        dm1_timer_counter = 0;
    }

    return G_SOURCE_CONTINUE; 
}

// --- Função Principal ---
int main(int argc, char **argv) {
    // 1. Inicializa Hardware CAN 
    if (initialize_can_hardware() != 0) {
        fprintf(stderr, "Erro fatal: Falha ao inicializar o hardware CAN.\n");
        return 1;
    }
    
    // 2. Define dados iniciais de simulação
    set_current_data(800, 32, 85, 0); 

    // 3. Inicializa GTK
    // CORREÇÃO: G_APPLICATION_FLAGS_NONE substitudo por G_APPLICATION_DEFAULT_FLAGS
    GtkApplication *app = gtk_application_new("org.uds.j1939server", G_APPLICATION_DEFAULT_FLAGS);
    
    // Conecta a função de ativação da GUI (que está em gui.c)
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    
    // 4. Inicia o Timer de Polling (a cada 10ms)
    // Este timer cuida tanto de ler o CAN quanto de enviar o DM1
    g_timeout_add(POLL_INTERVAL_MS, can_poll_callback, NULL);

    // 5. Roda o Loop Principal GTK
    int status = run_gui(app, argc, argv);
    
    g_object_unref(app);
    
    return status;
}