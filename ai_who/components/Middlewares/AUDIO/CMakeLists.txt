list(APPEND srcs    wavplay.c)

idf_component_register(SRCS ${srcs}
                       INCLUDE_DIRS "."
                       REQUIRES BSP
                                fatfs
                                bsp_atk_dnesp32s3m
                    )