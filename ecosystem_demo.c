#include "memory_ecosystem.h"
#include <stdio.h>
#include <unistd.h>

void demo_basic_ecosystem() {
    printf("DEMO: Ecosistema Básico de Memoria\n");
    printf("═══════════════════════════════════\n\n");

    // 1. Crear ecosistema
    PoolTreeManager* ecosystem = ecosystem_create(64 * 1024 * 1024, "Sistema Principal");

    // 2. Crear pools especializados
    Memo_Pool* network_pool = ecosystem_create_pool(ecosystem, NULL,
                                                   16 * 1024 * 1024, PRIORITY_CRITICAL,
                                                   "Pool de Red");

    Memo_Pool* file_pool = ecosystem_create_pool(ecosystem, NULL,
                                                8 * 1024 * 1024, PRIORITY_HIGH,
                                                "Pool de Archivos");

    Memo_Pool* cache_pool = ecosystem_create_pool(ecosystem, NULL,
                                                 4 * 1024 * 1024, PRIORITY_LOW,
                                                 "Pool de Cache");

    // 3. Asignar memoria con diferentes prioridades
    printf("\nASIGNANDO MEMORIA:\n");

    DistributedVar* network_buffer = ecosystem_alloc_network(ecosystem, 2 * 1024 * 1024,
                                                           "Buffer de red grande");

    DistributedVar* file_data = ecosystem_alloc_file(ecosystem, 1 * 1024 * 1024,
                                                    "Datos de archivo");

    DistributedVar* cache_data = ecosystem_alloc(ecosystem, 512 * 1024, PRIORITY_LOW,
                                                ALLOC_STRATEGY_CONTIGUOUS,
                                                "Cache temporal");

    // 4. Demostrar sistema de préstamos
    printf("\nDEMOSTRANDO SISTEMA DE PRÉSTAMOS:\n");

    // El pool de cache necesita más memoria
    MemoryLoan* loan = ecosystem_create_loan(file_pool, cache_pool,
                                            256 * 1024, 0.08);

    if (loan) {
        printf("   Préstamo exitoso - cache_pool ahora tiene más memoria\n");

        // Usar la memoria prestada
        DistributedVar* more_cache = ecosystem_alloc(ecosystem, 200 * 1024, PRIORITY_LOW,
                                                    ALLOC_STRATEGY_CONTIGUOUS,
                                                    "Cache con memoria prestada");

        // Pagar parte del préstamo
        ecosystem_repay_loan(loan, 100 * 1024);
        printf("   Préstamo parcialmente pagado\n");

        if (more_cache) {
            ecosystem_free(more_cache);
        }

        // Pagar el resto
        ecosystem_repay_loan(loan, 156 * 1024); // 156 + interés
        printf("   Préstamo completamente pagado\n");
    }

    // 5. Mostrar estadísticas
    printf("\nESTADÍSTICAS FINALES:\n");
    ecosystem_print_stats(ecosystem);

    // 6. Limpiar
    printf("\nLIMPIANDO:\n");
    if (network_buffer) ecosystem_free(network_buffer);
    if (file_data) ecosystem_free(file_data);
    if (cache_data) ecosystem_free(cache_data);

    ecosystem_destroy(ecosystem);
    printf("Demo completada exitosamente!\n\n");
}

void demo_market_mechanics() {
    printf("DEMO: Mecánicas de Mercado\n");
    printf("═══════════════════════════════════\n\n");

    PoolTreeManager* ecosystem = ecosystem_create(32 * 1024 * 1024, "Mercado Demo");

    // Crear pools con diferentes características de mercado
    Memo_Pool* bank_pool = ecosystem_create_pool(ecosystem, NULL,
                                                8 * 1024 * 1024, PRIORITY_NORMAL,
                                                "Banco Central");
    bank_pool->can_lend = true;
    bank_pool->base_interest_rate = 0.03;

    Memo_Pool* startup_pool = ecosystem_create_pool(ecosystem, NULL,
                                                   2 * 1024 * 1024, PRIORITY_HIGH,
                                                   "Startup Hambrienta");
    startup_pool->can_borrow = true;

    Memo_Pool* investor_pool = ecosystem_create_pool(ecosystem, NULL,
                                                     4 * 1024 * 1024, PRIORITY_LOW,
                                                     "Inversor Rico");
    investor_pool->can_lend = true;
    investor_pool->base_interest_rate = 0.10;

    printf("\n💸 SIMULANDO MERCADO:\n");

    // Startup necesita capital
    MemoryLoan* seed_round = ecosystem_create_loan(bank_pool, startup_pool,
                                                  512 * 1024, 0.05);

    MemoryLoan* series_a = ecosystem_create_loan(investor_pool, startup_pool,
                                                256 * 1024, 0.12);

    if (seed_round && series_a) {
        printf(" Startup consiguió financiamiento:\n");
        printf("   - Ronda semilla: %.2f KB al 5%%\n", 512 * 1024 / 1024.0);
        printf("   - Serie A: %.2f KB al 12%%\n", 256 * 1024 / 1024.0);

        // Startup usa el dinero
        DistributedVar* product = ecosystem_alloc(ecosystem, 700 * 1024, PRIORITY_HIGH,
                                                 ALLOC_STRATEGY_CONTIGUOUS,
                                                 "Producto MVP");

        if (product) {
            printf(" Startup desarrolla producto con capital\n");

            // Pagar préstamos cuando tenga éxito
            sleep(1);
            ecosystem_repay_loan(seed_round, 512 * 1024);
            ecosystem_repay_loan(series_a, 256 * 1024);
            printf(" Startup paga todos los préstamos (éxito!)\n");

            ecosystem_free(product);
        }
    }

    ecosystem_print_stats(ecosystem);
    ecosystem_destroy(ecosystem);
}

int main() {
    printf("DEMOSTRACIÓN DEL ECOSISTEMA DE MEMORIA\n");
    printf("══════════════════════════════════════════\n\n");

    demo_basic_ecosystem();
    demo_market_mechanics();

    printf("Todas las demostraciones completadas!\n");
    return 0;
}
