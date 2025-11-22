#include "memory_ecosystem.h"
#include <stdio.h>
#include <assert.h>

void test_basic_allocation() {
    printf("=== TEST 1: Basic Allocation ===\n");

    PoolTreeManager* manager = pool_tree_create(1024 * 1024); // 1MB
    assert(manager != NULL);

    DistributedVar* data = pool_alloc_auto(manager->root, 1024); // 1KB
    assert(data != NULL);
    assert(data->fragment_count == 1);
    assert(data->total_size == 1024);

    printf("Basic allocation successful\n");

    pool_free_auto(data);
    pool_tree_destroy(manager);
    printf("Basic cleanup successful\n\n");
}

void test_priority_pools() {
    printf("=== TEST 2: Priority Pools ===\n");

    PoolTreeManager* manager = pool_tree_create(1024 * 1024);

    // Crear pools especializados
    Memo_Pool* network_pool = pool_tree_add_child(manager, NULL, 256 * 1024, PRIORITY_CRITICAL);
    Memo_Pool* file_pool = pool_tree_add_child(manager, NULL, 128 * 1024, PRIORITY_HIGH);

    assert(network_pool != NULL);
    assert(file_pool != NULL);
    assert(network_pool->priority == PRIORITY_CRITICAL);
    assert(file_pool->priority == PRIORITY_HIGH);

    printf("Priority pools created successfully\n");

    // Probar asignación de alta prioridad
    DistributedVar* net_data = pool_alloc_network_data(8192);
    DistributedVar* file_data = pool_alloc_file_data(4096);

    assert(net_data != NULL);
    assert(file_data != NULL);

    printf("High-priority allocation successful\n");

    pool_free_auto(net_data);
    pool_free_auto(file_data);
    pool_tree_destroy(manager);
    printf("Priority test cleanup successful\n\n");
}

void test_memory_tracking() {
    printf("=== TEST 3: Memory Tracking ===\n");

    PoolTreeManager* manager = pool_tree_create(2 * 1024 * 1024); // 2MB

    size_t initial_used = manager->used_memory;

    DistributedVar* data1 = pool_alloc_auto(manager->root, 512 * 1024); // 512KB
    DistributedVar* data2 = pool_alloc_auto(manager->root, 256 * 1024); // 256KB

    assert(data1 != NULL);
    assert(data2 != NULL);

    // Verificar que el uso de memoria se actualizó
    assert(manager->used_memory >= initial_used + 768 * 1024);

    printf("Memory tracking working\n");
    printf("  Initial used: %zu bytes\n", initial_used);
    printf("  Current used: %zu bytes\n", manager->used_memory);

    pool_free_auto(data1);
    pool_free_auto(data2);
    pool_tree_destroy(manager);
    printf("✓ Memory tracking test completed\n\n");
}

int main() {
    printf("Starting Memory Ecosystem Tests...\n\n");

    test_basic_allocation();
    test_priority_pools();
    test_memory_tracking();

    printf("All tests passed!\n");
    return 0;
}
