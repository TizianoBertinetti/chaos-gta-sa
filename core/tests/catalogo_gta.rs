//! El catálogo de efectos de GTA SA contra el código del mod. Va aparte de `src/`, que es igual en los dos Chaos.

use chaos_core::engine::{game_text, parse_effects, EMPTY_EFFECT_ID};
use regex::Regex;
use std::collections::BTreeSet;

/// Los ids que registra el mod (sus `DEFINE_EFFECT`) menos el efecto vacío, que es interno.
fn mod_effect_ids() -> BTreeSet<String> {
    fn walk(dir: &std::path::Path, re: &Regex, out: &mut BTreeSet<String>) {
        for entry in std::fs::read_dir(dir).expect("mod/src") {
            let path = entry.expect("mod/src").path();
            if path.is_dir() {
                walk(&path, re, out);
            } else if path.extension().is_some_and(|e| e == "cpp") {
                let code = String::from_utf8_lossy(&std::fs::read(&path).expect("fuente del mod")).into_owned();
                out.extend(re.captures_iter(&code).map(|c| c[1].to_string()));
            }
        }
    }
    let re = Regex::new(r#"(?m)^[ \t]*DEFINE_EFFECT\s*\(\s*[\w:<>]+\s*,\s*"([^"]+)""#).expect("regex");
    let mut ids = BTreeSet::new();
    walk(&std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("../mod/src/gtasa"), &re, &mut ids);
    walk(&std::path::Path::new(env!("CARGO_MANIFEST_DIR")).join("../mod/src/shared"), &re, &mut ids);
    ids.remove(EMPTY_EFFECT_ID);
    ids
}

const CATALOG: &str = include_str!("../../GTA SA/assets/chaos_effects.json");

#[test]
fn el_catalogo_coincide_con_los_efectos_del_mod() {
    let effects = parse_effects(CATALOG);
    let catalog: BTreeSet<String> = effects.iter().map(|e| e.id.clone()).collect();
    assert_eq!(catalog.len(), effects.len(), "ids repetidos");
    assert!(effects.iter().all(|e| e.name != e.id && !e.name.trim().is_empty()), "efectos sin nombre");
    assert_eq!(catalog, mod_effect_ids());
}

#[test]
fn los_textos_para_el_juego_son_ascii() {
    assert_eq!(game_text("¡Súper Puñetazos! · ¿Cuánto? «ya»…"), "Super Punietazos! - Cuanto? \"ya\"...");
    assert_eq!(game_text("~r~Ñandú 🎮 día"), "-r-Niandu  dia");
    for effect in parse_effects(CATALOG) {
        let text = game_text(&effect.name);
        assert!(text.is_ascii() && !text.trim().is_empty(), "{}", effect.name);
    }
}
