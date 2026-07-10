# WaveSim
An FDTD wave simulator application written in C and configured with a YAML file.

## Build Instructions
### Linux
```bash
git clone https://github.com/npmarshall/wavesim.git && cd wavesim
mkdir build && cd build
cmake ..
make
sudo make install
```

### MSVC
```powershell
git clone https://github.com/npmarshall/wavesim.git; cd wavesim
mkdir build; cd build
cmake ..
cmake --build . --config Release
cmake --install .
```
> [!NOTE]
> The install command will need to be run in a Powershell with admin privileges

## Running An Example Configuration
Call wavesim from its install directory if it isn't in your path, and try running the single source configuration:
```bash
<path to wavesim>/wavesim <path to wavesim repo>/wavesim/examples/single_source.yaml
```
Rendered frames will be placed in a directory named "output_frames" in the current working directory.

You can use ffmpeg to merge the frames into a movie. For example:
```bash
ffmpeg -y -framerate 30 -i output_frames/frame_%04d.ppm -c:v libx264 -pix_fmt yuv420p -crf 18 single_source.mp4
```
