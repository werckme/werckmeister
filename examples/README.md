# Werckmeister Examples

Use [Werckmeister manual](https://www.werckme.org/manual) as a reference.

## Getting started

### 1. Create your instrument config

All examples share the same instruments. They are defined in one config file,
so you only have to set up your MIDI device once.

Copy `instrument.config.example` to `instrument.config`:


### 2. Find your device

Werckmeister needs a device to play on. You have two options.
**Option A: a MIDI device** (a hardware synth, a software synth, your DAW, ...)
List the available MIDI devices:

```
sheetp --list
```

You get an output like this:

```
0: Midi Through
1: FLUID Synth (1234)
2: USB-Midi Port
```

Open `instrument.config` and change the `device` line so that `_useDevice`
matches a part of your device name:

```
device: MyDevice  midi  _useDevice="FLUID";
```

Instead of the name you can also use the port number: `_usePort=1`.

**Option B: the internal FluidSynth**

If you have no MIDI device, Werckmeister can play the sheets with its internal
FluidSynth. You need a General MIDI soundfont (`.sf2`), for example `FluidR3_GM.sf2`.
Open `instrument.config`, comment out the `midi` device line and use this one instead:

```
device: MyDevice  fluidSynth  _useFont="/path/to/FluidR3_GM.sf2";
```

### 3. Play an example

Every example lives in its own folder, together with the files it needs
(templates, scripts, ...). All examples share `instrument.config` from this folder.

Open a terminal in this folder and run:

```
sheetp 01_a_simple_melody/01_a_simple_melody.sheet
```

To create a MIDI file instead:

```
sheetc 01_a_simple_melody/01_a_simple_melody.sheet
```
