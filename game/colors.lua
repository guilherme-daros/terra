-- Palette, as { r, g, b, a } from 0 to 1.
local colors = {
    white           = { 1.0, 1.0, 1.0, 1.0 },
    black           = { 0.0, 0.0, 0.0, 1.0 },
    overlayBg       = { 0.0, 0.0, 0.0, 0.68 },

    titleText       = { 0.3, 0.85, 1.0, 0.95 },
    menuBoxBg       = { 0.1, 0.15, 0.25, 0.75 },
    menuBoxBorder   = { 0.3, 0.6, 0.9, 0.80 },
    menuTextPrimary = { 1.0, 1.0, 1.0, 0.95 },
    menuTextBody    = { 0.85, 0.9, 1.0, 0.90 },
    menuTextFooter  = { 0.7, 0.8, 0.95, 0.80 },
    menuPrompt      = { 1.0, 0.9, 0.3, 1.00 },
    pauseHeader     = { 1.0, 0.3, 0.4, 0.95 },

    hpBg            = { 0.15, 0.2, 0.3, 0.80 },
    hpBorder        = { 1.0, 1.0, 1.0, 0.80 },
    heartIcon       = { 1.0, 0.35, 0.4, 0.95 },
    scoreText       = { 1.0, 1.0, 1.0, 0.95 },
    highScoreText   = { 0.7, 0.7, 0.8, 0.75 },
    waveText        = { 0.4, 0.9, 1.0, 0.95 },
    activeTriple    = { 1.0, 0.8, 0.2, 0.95 },
    activeShield    = { 0.3, 0.75, 1.0, 0.95 },

    playerHullFill  = { 0.2, 0.8, 1.0, 1.00 },
    playerHullLine  = { 0.9, 0.95, 1.0, 1.00 },
    playerCockpit   = { 1.0, 0.3, 0.5, 1.00 },
    playerShield    = { 0.3, 0.7, 1.0, 0.40 },
    flameOuter      = { 1.0, 0.5, 0.1, 0.90 },
    flameInner      = { 1.0, 0.9, 0.2, 0.90 },

    bulletPlayer    = { 0.3, 0.9, 1.0, 1.00 },
    bulletEnemy     = { 1.0, 0.2, 0.3, 1.00 },

    asteroidFill    = { 0.7, 0.7, 0.75, 0.90 },
    asteroidLine    = { 1.0, 1.0, 1.0, 0.80 },
    droneFill       = { 1.0, 0.3, 0.4, 1.00 },
    droneLine       = { 1.0, 1.0, 1.0, 0.90 },
    droneEye        = { 1.0, 1.0, 0.0, 1.00 },

    powerupHealth   = { 0.2, 1.0, 0.3, 1.00 },
    powerupTriple   = { 1.0, 0.8, 0.2, 1.00 },
    powerupShield   = { 0.3, 0.7, 1.0, 1.00 },
    powerupIcon     = { 0.1, 0.1, 0.15, 0.95 },

    thrusterSpark   = { 1.0, 0.5, 0.1 },
    damageSpark     = { 1.0, 0.2, 0.2 },
}

-- Sets the drawing colour by name or value, optionally overriding alpha.
function colors.set(color, alpha)
    local c = type(color) == "string" and colors[color] or color
    gfx.setColor(c[1], c[2], c[3], alpha or c[4] or 1.0)
end

-- A burst of sparks in a palette colour.
function colors.burst(x, y, count, color, min_speed, max_speed, min_life, max_life, size)
    local c = type(color) == "string" and colors[color] or color
    particles.emit(x, y, count, c[1], c[2], c[3], min_speed, max_speed, min_life, max_life, size)
end

return colors
