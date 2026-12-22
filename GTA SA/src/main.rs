//! Chaos Mod de GTA San Andreas: la app abre el WebSocket y TrilogyChaosMod se conecta.
#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

use chaos_core::engine::Game;

fn main() -> Result<(), Box<dyn std::error::Error>> {
    chaos_core::run(chaos_core::GameSpec {
        game: Game::Sa,
        app_id: "Chaos GTA SA",
        title: "Chaos Mod · GTA San Andreas",
        effects: include_str!("../assets/chaos_effects.json"),
        icon: include_bytes!("../assets/icon.png"),
        repo: "TizianoBertinetti/chaos-gta-sa",
    })?;
    Ok(())
}
