set(scr_dirs
            SDIO
            I2S
            ES8311
            KEY
            SPI
            LED
            LCD)

set(include_dirs
            SDIO
            I2S
            ES8311
            KEY
            SPI
            LED
            LCD)

set(requires
            MYFATFS
            fatfs
            bsp_atk_dnesp32s3m
            esp_codec_dev
            esp_driver_gpio
            esp32-camera)


idf_component_register(SRC_DIRS ${scr_dirs}
                       INCLUDE_DIRS ${include_dirs} 
                       REQUIRES ${requires})

component_compile_options(-ffast-math -O3 -Wno-error=format -Wno-format)