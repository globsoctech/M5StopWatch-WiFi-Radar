# Render and check the watch UI

The monitor uses the same C++ drawing code on the host and on the watch. With a C++14 compiler on a Mac or Linux machine run these commands from the project root.

```sh
mkdir -p build/pl build/en
c++ -std=c++14 tests/preview.cpp -o build/preview
(cd build/pl && ../preview)
(cd build/en && ../preview en)
```

Each run writes ten PPM images with synthetic readings. Assertions check language button hitboxes, signal loss, beep intervals, ten simulated steps, a right turn, best-cell selection and the 500-cell limit. These tests do not access the radio or the USB device.

- `src/model.h` handles measurements, motion, grid coordinates and language choice.
- `src/view.h` renders the display with the bitmap data in `src/glyphs.h`.
- `src/main.cpp` manages hardware, user input and language preferences.
- `src/link.h` and `src/ca.h` implement the HTTPS transfer test and certificate trust list.
