- **Rivers, lakes, shores, and rain now play their ambient sound in campaigns and custom maps.**
  `RegisterStackedSound`/`UnregisterStackedSound` regions and `Weather.slk` rain and snow
  ambient sounds stack into one loop per sound, fade smoothly in and out around their
  cutoff distance, pan toward nearby water, and survive save/load (#3460).
