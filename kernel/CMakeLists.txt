cmake_minimum_required(VERSION 4.2)
target_sources(auranx PRIVATE
        kernel_companion.cpp
        types.h
        kauto.h
        memory/k_memory_manager.cpp
        memory/k_memory_manager.h
        memory/k_region.h
        memory/heap.cpp
        memory/heap.h
        kslab_heap.cpp
        kslab_heap.h
        hipc/kport.cpp
        hipc/kport.h

        process/file_descriptor_handler.cpp
        process/file_descriptor_handler.h
        process/kprocess.cpp
        process/kprocess.h
        process/kthread.cpp
        process/kthread.h
        kscheduler.cpp
)