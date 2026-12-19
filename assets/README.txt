background.jpg        cabin-window photo used on every screen (replace with any photo, keep the name)
wing.png + wing.txt   the wing cut out of that photo (stays still while the clouds move past it)
clouds_far.png, clouds_near.png   drifting cloud layers
intro/                start-up video as numbered 1280x720 (HD) pictures frame_0001.jpg ... + fps.txt (24 frames/second, no sound)
                      To change the video: extract frames with   ffmpeg -i clip.mp4 -q:v 2 -vf scale=1280:720 intro/frame_%04d.jpg
                      and write the clip's frames-per-second into intro/fps.txt
map_world.png, map_pakistan.png   schematic route maps (hand-drawn outlines, not survey-accurate)
ticket_art.png        aeroplane picture on the boarding pass (animated by the program)
sounds/               swoosh (section change), click, success, error
font.otf, font_bold.otf   Inter (SIL Open Font License, see INTER_LICENSE.txt)
font.ttf, font_bold.ttf   DejaVu Sans - only used if the Inter files are missing
Everything here is copied next to skydesk.exe on every build.
