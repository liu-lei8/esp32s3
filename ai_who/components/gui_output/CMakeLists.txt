set(scr_dirs
            "."
            custom
            generated
            generated/screens
            generated/events
            generated/assets/fonts
            generated/assets/images)

set(include_dirs
            custom
            generated
            generated/screens
            generated/events
            generated/assets
            generated/assets/fonts
            generated/assets/images)

set(requires
            lvgl__lvgl)


idf_component_register(SRC_DIRS ${scr_dirs}
                       INCLUDE_DIRS ${include_dirs} 
                       REQUIRES ${requires})

component_compile_options(-ffast-math -O3 -Wno-error=format -Wno-format)