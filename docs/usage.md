# Using Keyring Cam

![Keyring Cam with the Warm Afternoon look](assets/screenshots/keyringcam-warm-light.png)

The screen has three parts: the viewfinder on the left, the current look on the right, and five
actions at the bottom. Everything works from the keyboard.

| Key | Action |
| --- | --- |
| `4` (hold) or hold `ESC` | Exit |
| `5` | Previous look |
| `6` | Take a photo |
| `7` | Next look |
| `8` | Surprise me: a random look, never the one you have |
| `Fn` + `H` | Keyboard help |
| `Fn` + `J` | Screenshot |

The first look is always **Natural**, the photo without any look. The number under the name shows
where you are, for example `2/6`.

!!! warning "Not a working camera yet"
    The viewfinder shows a generated test scene, marked **SIMULATION**, with the chosen look
    applied. The live camera image (roadmap step 6c) and saving photos (step 8) come next.
    Until then the shutter answers "No camera available" instead of pretending.

## Light and dark

The theme follows `dark_mode` in the configuration file (`config/keyringcam.conf` in the simulator,
`~/.config/keyringcam/keyringcam.conf` on the device).

![Mono look in dark mode](assets/screenshots/keyringcam-mono-dark.png)
![Pop look in dark mode](assets/screenshots/keyringcam-pop-dark.png)
