"""Optional independent video reference using a locally installed libretro core."""
import ctypes as c


class Game(c.Structure):
    _fields_ = [("path", c.c_char_p), ("data", c.c_void_p),
                ("size", c.c_size_t), ("meta", c.c_char_p)]


def run(library, rom, keys):
    core = c.CDLL(library)
    u, p, size = c.c_uint, c.c_void_p, c.c_size_t
    frames = []
    pixels = 0
    buttons = 0

    @c.CFUNCTYPE(c.c_bool, u, p)
    def environment(cmd, data):
        nonlocal pixels
        if cmd == 3:
            c.c_bool.from_address(data).value = True
            return True
        if cmd == 10:  # RETRO_ENVIRONMENT_SET_PIXEL_FORMAT
            pixels = u.from_address(data).value
            return pixels in (0, 1, 2)
        return False

    @c.CFUNCTYPE(None, p, u, u, size)
    def video(data, w, h, pitch):
        if not data:
            frames.append(frames[-1])
            return
        pixel = c.c_uint32 if pixels == 1 else c.c_uint16
        frames.append([v for y in range(h) for v in (pixel*w).from_address(data+y*pitch)])

    @c.CFUNCTYPE(c.c_int16, u, u, u, u)
    def state(port, device, index, button):
        masks = {0: 32, 2: 64, 3: 128, 4: 4, 5: 8, 6: 2, 7: 1, 8: 16}
        return int(port == 0 and bool(buttons & masks.get(button, 0)))

    poll = c.CFUNCTYPE(None)(lambda: None)
    sample = c.CFUNCTYPE(None, c.c_int16, c.c_int16)(lambda a, b: None)
    batch = c.CFUNCTYPE(size, p, size)(lambda data, n: n)
    core.retro_set_environment(environment)
    core.retro_set_video_refresh(video)
    core.retro_set_input_state(state)
    core.retro_set_input_poll(poll)
    core.retro_set_audio_sample(sample)
    core.retro_set_audio_sample_batch(batch)
    core.retro_init()
    data = c.create_string_buffer(rom)
    game = Game(None, c.addressof(data), len(rom), None)
    core.retro_load_game.restype = c.c_bool
    if not core.retro_load_game(c.byref(game)):
        raise RuntimeError("Gambatte rejected ROM")
    for buttons in keys:
        core.retro_run()
    core.retro_unload_game()
    core.retro_deinit()
    colors = sorted({v for frame in frames for v in frame}, reverse=True)
    if len(frames) != len(keys) or len(colors) != 4:
        raise RuntimeError(f"Gambatte frames={len(frames)} colors={colors}")
    mapping = {v: i for i, v in enumerate(colors)}
    return [bytes(mapping[v] for v in frame) for frame in frames]
