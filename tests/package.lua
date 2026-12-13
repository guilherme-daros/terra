-- Run against an installed copy: the sample mods beside it must load unaided.
return function(t)
    assert(#mods.ids() >= 2, "no mods found beside the game")
    assert(mods.error("wasp") == "", mods.error("wasp"))
    assert(mods.error("aurora") == "", mods.error("aurora"))
    t.press("return")
    t.step(120)
    assert(base.state() == "playing")
end
