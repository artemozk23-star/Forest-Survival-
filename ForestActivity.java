package com.forest.game;

import org.libsdl.app.SDLActivity;

/** Точка входа: SDLActivity загрузит нативные библиотеки и запустит main() из forest_game.cpp. */
public class ForestActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "SDL2_ttf", "main" };
    }
}
