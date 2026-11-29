# Using Keychain Camera

![Keychain Camera with the Warm Afternoon look](assets/screenshots/keychain-camera-warm-light.png)

The screen has three parts: the viewfinder on the left, the current look on the right, and five
keys at the bottom. Everything works from the keyboard.

| Key | Camera | Gallery |
| --- | --- | --- |
| `4` | Open the gallery | Back to the camera |
| `5` | Previous look | Newer photo |
| `6` | Take a photo | Full screen |
| `7` | Next look | Older photo |
| `8` | Surprise me: a random look, never the one you have | Delete the photo: `8` again confirms |
| `ESC` | Hold to exit | Back to the camera, or cancel a delete |
| `Fn` + `H` | Keyboard help | Keyboard help |
| `Fn` + `J` | Screenshot | Screenshot |

The first look is always **Natural**, the photo without any look. Keychain Camera remembers the
look you used last and starts on it next time. The number under the name shows
where you are, for example `2/6`.

The screen stays quiet. The line under the look only appears when there is something to say:

| You see | It means |
| --- | --- |
| `…` | A photo is being taken; looks are locked until it is saved |
| `Saved` | The photo is in `~/Pictures/KeychainCamera` |
| `Not saved` | The photo could not be written (for example, the card is full) |
| `Camera error` | The camera did not deliver a photo in time |
| `No camera` | There is no camera, as in the desktop simulator |
| `No looks` | Surprise needs at least one look besides Natural |

## Gallery

Press `4` to see your photos, newest first, where the viewfinder was. The number beside a photo
shows where you are, for example `2/12`; `No photos` means none have been taken yet. Press `4` or `ESC`
to go back and shoot.

Press `6` to see the whole photo on the full screen; `5` and `7` still move between photos, and
any other key or `ESC` brings the gallery back.

To delete a photo, press `8`: the number becomes `Click again to delete`. Press `8` again to delete it for good,
or any other key or `ESC` to keep it. The gallery then shows the next older photo.

## Photos

Each shot plays a short beep-beep-click, like a 2000s pocket camera.

Photos are 1640 × 1232 JPEGs with the look already applied, named after the time they were
taken, for example `KC_20261128_150239.jpg`. Copy them to a computer with `scp`, a USB cable or
the Files app.

In the desktop simulator there is no camera: the viewfinder shows a generated scene marked
**SIMULATION**, so you can still try the looks.

## Light and dark

The theme follows `dark_mode` (`yes` or `no`) in the `[application]` section of
`~/.config/keychain-camera/keychain-camera.conf`, or of `/etc/keychain-camera.conf` when you have no file of your
own. In the simulator it is `config/keychain-camera.conf` in the repository.

![Mono look in dark mode](assets/screenshots/keychain-camera-mono-dark.png)
![Pop look in dark mode](assets/screenshots/keychain-camera-pop-dark.png)
