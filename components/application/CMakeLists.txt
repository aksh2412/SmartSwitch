idf_component_register(SRCS "device.c" "device_config.c" "endpoint.c" "networks.c" "regulator.c" "energy_monitor.c"
                    INCLUDE_DIRS "include"
                    REQUIRES HA aws)
