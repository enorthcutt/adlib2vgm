import music21
import sys

def main():
    if len(sys.argv) != 2:
        print("Usage: python m21_to_raw.py <input_file>")
        sys.exit(1)

    input_file = sys.argv[1]

    try:
        # Load the score
        score = music21.converter.parse(input_file)

        # Iterate over all elements in the score
        for element in score.flat.notesAndRests:
            if isinstance(element, music21.note.Note):
                # For simplicity, we'll just print pitch and duration
                # A real implementation would need to map this to OPL2/3 registers
                print(f"NOTE,{element.pitch.midi},{element.duration.quarterLength}")
            elif isinstance(element, music21.note.Rest):
                print(f"REST,{element.duration.quarterLength}")
            elif isinstance(element, music21.chord.Chord):
                # Handle chords by taking the highest note
                highest_pitch = max([p.midi for p in element.pitches])
                print(f"CHORD,{highest_pitch},{element.duration.quarterLength}")

    except Exception as e:
        print(f"Error processing file: {e}", file=sys.stderr)
        sys.exit(1)

if __name__ == "__main__":
    main()