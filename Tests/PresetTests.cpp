/*
    Tests for Tape Stop's presets.

    Drives the real TapeStopAudioProcessor's PresetManager in a temporary
    folder (never the user's own presets), then the editor's preset window and
    presets panel headlessly: the arrows, the panel's list and keys, and the
    save and delete prompts.

    Same plain check() + int main() shape as the engine tests, so it plugs
    into CTest without a framework. On Linux CTest runs it under xvfb-run.
*/

#include <juce_audio_utils/juce_audio_utils.h>

#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <atomic>
#include <string>
#include <thread>

namespace
{
int failures = 0;

void check (bool condition, const std::string& what)
{
    std::printf ("  [%s] %s\n", condition ? "pass" : "FAIL", what.c_str());
    if (! condition)
        ++failures;
}

bool approx (float a, float b, float tolerance = 1.0e-3f) { return std::abs (a - b) <= tolerance; }

float param (TapeStopAudioProcessor& p, const char* id)
{
    return p.getApvts().getRawParameterValue (id)->load();
}

void setParam (TapeStopAudioProcessor& p, const char* id, float value)
{
    auto* prm = p.getApvts().getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (value));
}

template <typename T>
T* findChild (juce::Component& parent)
{
    for (auto* child : parent.getChildren())
    {
        if (auto* found = dynamic_cast<T*> (child))
            return found;
        if (auto* deeper = findChild<T> (*child))
            return deeper;
    }
    return nullptr;
}

void pump()
{
    juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
}

//==============================================================================
void testFactoryPresets (TapeStopAudioProcessor& p)
{
    std::printf ("Factory presets:\n");
    auto& presets = p.getPresets();
    const auto& factory = presets.getConfig().factory;
    check (factory.size() >= 5 && factory.size() <= 6, "Tape Stop comes with five or six presets");

    bool allKnown = true;
    bool allInRange = true;
    for (const auto& f : factory)
        for (const auto& [id, value] : f.values)
        {
            const auto* prm = dynamic_cast<juce::RangedAudioParameter*> (p.getApvts().getParameter (id));
            allKnown = allKnown && prm != nullptr && presets.isSoundParameter (id);
            if (prm != nullptr)
                allInRange = allInRange && approx (prm->convertFrom0to1 (prm->convertTo0to1 (value)), value, 0.51f);
        }
    check (allKnown, "each sets only parameters that a preset holds");
    check (allInRange, "and only to values inside their ranges");

    check (presets.installFactoryPresets() == (int) factory.size() && presets.getPresets().size() == (int) factory.size(),
           "they're written into the presets folder");
    check (presets.installFactoryPresets() == 0, "only once");
    presets.fileFor (factory.front().name).deleteFile();
    check (presets.installFactoryPresets() == 0 && ! presets.fileFor (factory.front().name).existsAsFile(),
           "and one that was deleted stays deleted");
    presets.getFolder().getChildFile (".factory-presets-1").deleteFile();
    presets.installFactoryPresets();
    check (presets.fileFor (factory.front().name).existsAsFile(), "(the marker in the folder is what records it)");

    // Each one loads, setting what it lists and defaulting the rest.
    for (const auto& f : factory)
    {
        setParam (p, "stopTime", 4321.0f);
        setParam (p, "stop", 1.0f);
        const bool loaded = presets.load (presets.fileFor (f.name)).isEmpty() && presets.getCurrentName() == f.name;
        bool matches = true;
        for (const auto& [id, value] : f.values)
            matches = matches && approx (param (p, id.toRawUTF8()), value, 0.51f);
        const bool mentionsStopTime = std::any_of (f.values.begin(), f.values.end(), [] (const auto& v) { return v.first == "stopTime"; });
        if (! mentionsStopTime)
            matches = matches && approx (param (p, "stopTime"), 500.0f, 0.51f);
        check (loaded && matches, "\"" + f.name.toStdString() + "\" loads as written");
        check (param (p, "stop") >= 0.5f, "  and leaves the STOP key as it was");
    }
    setParam (p, "stop", 0.0f);
    check (presets.isFactory ("Tape Halt") && ! presets.isFactory ("My Stop"), "factory presets are told apart by name");
}

void testUserPresets (TapeStopAudioProcessor& p, const juce::File& root)
{
    std::printf ("User presets:\n");
    auto& presets = p.getPresets();

    setParam (p, "stopTime", 1234.0f);
    setParam (p, "startTime", 777.0f);
    setParam (p, "curve", 0.9f);
    setParam (p, "returnMode", 0.0f);
    check (presets.save ("  ").isNotEmpty(), "a preset needs a name");
    check (presets.save ("My Stop").isEmpty() && presets.fileFor ("My Stop").existsAsFile() && presets.getCurrentName() == "My Stop",
           "the sound saves under its name and becomes the one in use");
    check (presets.fileFor ("My Stop").getFileExtension() == ".tapestop", "as a .tapestop file");

    const auto captured = presets.capture();
    check (! captured.getChildWithProperty ("id", "stop").isValid() && captured.getChildWithProperty ("id", "curve").isValid(),
           "a preset holds the sound, not the STOP key");

    presets.loadInit();
    check (presets.getCurrentName().isEmpty() && approx (param (p, "stopTime"), 500.0f, 0.51f)
             && approx (param (p, "startTime"), 300.0f, 0.51f) && approx (param (p, "curve"), 0.5f) && param (p, "returnMode") >= 0.5f,
           "Init brings back the default sound, with no preset named");

    check (presets.load (presets.fileFor ("My Stop")).isEmpty() && approx (param (p, "stopTime"), 1234.0f, 0.51f)
             && approx (param (p, "startTime"), 777.0f, 0.51f) && approx (param (p, "curve"), 0.9f) && param (p, "returnMode") < 0.5f,
           "the preset loads back exactly");

    setParam (p, "curve", 0.2f);
    check (presets.currentIsSaved() && presets.update().isEmpty(), "UPDATE writes over the preset in use");
    setParam (p, "curve", 0.7f);
    presets.load (presets.fileFor ("My Stop"));
    check (approx (param (p, "curve"), 0.2f), "with the sound as it was then");

    // An older preset that doesn't mention a setting: that setting goes to its default.
    const auto older = presets.fileFor ("Older");
    older.replaceWithText ("<TAPESTOP_PRESET version=\"1\"><PARAM id=\"stopTime\" value=\"900\"/></TAPESTOP_PRESET>");
    check (presets.load (older).isEmpty() && approx (param (p, "stopTime"), 900.0f, 0.51f) && approx (param (p, "curve"), 0.5f),
           "what a preset doesn't mention returns to its default");

    // A value that isn't a number counts as missing, rather than reaching the engine as NaN.
    const auto damaged = presets.fileFor ("Damaged");
    damaged.replaceWithText ("<TAPESTOP_PRESET version=\"1\"><PARAM id=\"curve\" value=\"nan\"/>"
                             "<PARAM id=\"stopTime\" value=\"inf\"/><PARAM id=\"startTime\" value=\"640\"/></TAPESTOP_PRESET>");
    check (presets.load (damaged).isEmpty() && approx (param (p, "curve"), 0.5f) && approx (param (p, "stopTime"), 500.0f, 0.51f)
             && approx (param (p, "startTime"), 640.0f, 0.51f),
           "a value that isn't a number returns that setting to its default");
    damaged.deleteFile();
    presets.load (older);

    const auto junk = root.getChildFile ("junk.tapestop");
    junk.replaceWithText ("not a preset");
    check (presets.load (junk).contains ("isn't a TapeStop preset") && presets.getCurrentName() == "Older",
           "a file that isn't a preset is refused, changing nothing");
    check (presets.importFrom (junk).isNotEmpty(), "and isn't imported");

    // Export and import.
    presets.load (presets.fileFor ("My Stop"));
    const auto exported = root.getChildFile ("Shared Stop");
    check (presets.exportTo (exported).isEmpty() && exported.withFileExtension (".tapestop").existsAsFile(),
           "a preset exports anywhere, as .tapestop");
    check (presets.importFrom (exported.withFileExtension (".tapestop")).isEmpty() && presets.fileFor ("Shared Stop").existsAsFile()
             && presets.getCurrentName() == "Shared Stop",
           "and imports into the presets folder");
    const int count = presets.getPresets().size();
    check (presets.importFrom (exported.withFileExtension (".tapestop")).isEmpty() && presets.getPresets().size() == count,
           "the same file imported again isn't copied twice");
    setParam (p, "curve", 0.95f);
    presets.exportTo (exported);
    check (presets.importFrom (exported.withFileExtension (".tapestop")).isEmpty() && presets.getPresets().size() == count + 1
             && presets.getCurrentName() == "Shared Stop (2)",
           "a different preset of the same name is numbered");

    check (presets.remove ("Shared Stop (2)").isEmpty() && ! presets.fileFor ("Shared Stop (2)").existsAsFile()
             && presets.getCurrentName().isEmpty(),
           "DELETE removes the file, and no preset is named any more");
    check (presets.remove ("Nothing Here").isNotEmpty(), "deleting a preset that isn't there says so");

    // The preset's name is kept with the project.
    presets.load (presets.fileFor ("Tape Halt"));
    juce::MemoryBlock saved;
    p.getStateInformation (saved);
    TapeStopAudioProcessor restored;
    restored.getPresets().setFolder (presets.getFolder());
    restored.setStateInformation (saved.getData(), (int) saved.getSize());
    check (restored.getPresets().getCurrentName() == "Tape Halt", "the preset's name is saved with the project");
    check (! p.getApvts().state.hasProperty ("presetName"),
           "  in the saved copy only: the live parameter tree isn't touched (a host may save from any thread)");

    presets.loadInit();
    p.getStateInformation (saved);
    restored.setStateInformation (saved.getData(), (int) saved.getSize());
    check (restored.getPresets().getCurrentName().isEmpty(), "  and a project with no preset in use restores none");

    // Init is the default sound's name, and a leading dot would hide the file.
    check (presets.save ("Init").contains ("Init is the default sound") && presets.save (" INIT ").isNotEmpty()
             && ! presets.fileFor ("Init").existsAsFile(),
           "no preset can be saved as Init");
    check (presets.save ("..Hidden").isEmpty() && presets.fileFor ("Hidden").existsAsFile() && presets.getCurrentName() == "Hidden",
           "a leading dot is dropped, so the file isn't hidden");
    presets.remove ("Hidden");
    check (presets.save (". .Hidden").isEmpty() && presets.fileFor ("Hidden").existsAsFile() && presets.getCurrentName() == "Hidden",
           "  and so is a run of dots and spaces");
    presets.remove ("Hidden");
    const auto initFile = root.getChildFile ("Init.tapestop");
    presets.exportTo (initFile);
    check (presets.importFrom (initFile).isEmpty() && presets.getCurrentName() == "Init (2)" && ! presets.fileFor ("Init").existsAsFile(),
           "an imported file called Init is kept as Init (2)");
    presets.remove ("Init (2)");

    // An Init.tapestop already in the folder (from before Init was reserved) gets the same rule.
    const auto oldInit = presets.fileFor ("Init");
    presets.exportTo (oldInit);
    check (presets.importFrom (oldInit).isEmpty() && presets.getCurrentName() == "Init (2)" && oldInit.existsAsFile(),
           "  wherever it is: one in the folder is imported as Init (2), and left as it was");
    presets.remove ("Init (2)");
    oldInit.deleteFile();

    // A name as long as a file name gets: the number still fits.
    const auto longName = juce::String::repeatedString ("a", 150);
    const auto longFile = root.getChildFile (longName + ".tapestop");
    setParam (p, "curve", 0.1f);
    presets.exportTo (longFile);
    presets.importFrom (longFile);
    const auto first = presets.getCurrentName();
    setParam (p, "curve", 0.3f);
    presets.exportTo (longFile);
    check (presets.importFrom (longFile).isEmpty() && presets.getCurrentName().endsWith (" (2)")
             && presets.getCurrentName().length() <= 128 && presets.fileFor (presets.getCurrentName()).existsAsFile()
             && presets.fileFor (first).existsAsFile(),
           "a different preset with a very long name is numbered too");
    presets.remove (presets.getCurrentName());
    presets.remove (first);
}

void testStateWhileLoading (TapeStopAudioProcessor& p)
{
    std::printf ("Saving the project while a preset loads:\n");
    auto& presets = p.getPresets();
    setParam (p, "curve", 0.15f);
    presets.save ("Low Curve");
    setParam (p, "curve", 0.85f);
    presets.save ("High Curve");

    // A host may save from its own thread. Whatever preset each copy names,
    // its parameters are that preset's.
    std::atomic<bool> loading { true };
    int named = 0, wrong = 0;
    std::thread host ([&]
    {
        while (loading)
        {
            const auto state = presets.copyState();
            const auto name = state.getProperty ("presetName").toString();
            const float curve = state.getChildWithProperty ("id", "curve").getProperty ("value");
            if (name.isEmpty())
                continue;
            ++named;
            if (! approx (curve, name == "Low Curve" ? 0.15f : 0.85f))
                ++wrong;
        }
    });
    for (int i = 0; i < 3000; ++i)
        presets.load (presets.fileFor (i % 2 == 0 ? "Low Curve" : "High Curve"));
    loading = false;
    host.join();
    check (named > 0 && wrong == 0, "a saved state's preset name always goes with its parameters ("
                                        + std::to_string (named) + " copies)");

    presets.remove ("Low Curve");
    presets.remove ("High Curve");
}

void testFactoryRetry (const juce::File& root)
{
    std::printf ("Factory presets that couldn't be written:\n");
    TapeStopAudioProcessor p;
    auto& presets = p.getPresets();
    presets.setFolder (root.getChildFile ("Retry"));
    const auto& factory = presets.getConfig().factory;

    // A folder where a preset's file should go stops that one being written.
    // It mustn't be empty: on Linux JUCE replaces a file by deleting what's
    // in the way first, and an empty folder can be deleted.
    const auto blocked = presets.fileFor (factory.front().name);
    blocked.getChildFile ("in the way").create();
    check (presets.installFactoryPresets() == (int) factory.size() - 1, "the others are written");
    const auto deleted = presets.fileFor (factory.back().name);
    deleted.deleteFile();
    blocked.deleteRecursively();
    check (presets.installFactoryPresets() == 1 && blocked.existsAsFile(), "and the missing one is tried again next time");
    check (! deleted.existsAsFile(), "  while one deleted since it was written stays deleted");
    check (presets.installFactoryPresets() == 0, "then, with all there, never again");
}

// Pro Tools won't make its plug-in window narrower than its own header, so the
// AAX opens wide enough to fill it, in the same 2:3 shape, and can't be made
// narrower; every other format keeps the 360 x 540 design size as its least.
void testProToolsEditorSize (const juce::File& folder)
{
    std::printf ("Editor size in Pro Tools:\n");

    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_AAX);
    TapeStopAudioProcessor aax;
    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
    aax.getPresets().setFolder (folder);
    std::unique_ptr<juce::AudioProcessorEditor> editor (aax.createEditor());

    check (editor->getWidth() == 456 && editor->getHeight() == 684, "an AAX editor opens at 456 x 684");
    editor->setBoundsConstrained ({ 0, 0, 360, 540 });   // as a drag of the resize corner would
    check (editor->getWidth() == 456 && editor->getHeight() == 684, "an AAX editor can't be made narrower than Pro Tools' header");
    editor->setBoundsConstrained ({ 0, 0, 720, 1080 });
    check (editor->getWidth() == 720 && editor->getHeight() == 1080, "an AAX editor still grows to twice the design size");

    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_VST3);
    TapeStopAudioProcessor vst3;
    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
    vst3.getPresets().setFolder (folder);
    std::unique_ptr<juce::AudioProcessorEditor> other (vst3.createEditor());
    check (other->getWidth() == 360 && other->getHeight() == 540, "other formats still open at the 360 x 540 design size");
}

void testEditor (TapeStopAudioProcessor& p)
{
    std::printf ("Preset window and panel:\n");
    auto& presets = p.getPresets();
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
    editor->setSize (360, 540);

    auto* window = findChild<Zanders::PresetWindow> (*editor);
    check (window != nullptr && window->isVisible(), "the header has a preset window");
    if (window == nullptr)
        return;

    const auto b = window->getBounds();
    check (b.getHeight() == 18 && b.getX() > 26 + 100 && b.getRight() <= 360 - 26 - 41 - 8 && b.getY() >= 26 && b.getBottom() <= 46,
           "18 px tall, between the wordmark and the theme switch");
    editor->setSize (720, 1080);
    check (window->getHeight() == 36, "it scales with the face");
    editor->setSize (360, 540);

    presets.loadInit();
    window->refresh();
    check (window->getLabel() == "PRESETS", "with none in use it reads PRESETS");

    const auto files = presets.getPresets();
    auto nameOf = [&files] (int i) { return files[(i + files.size()) % files.size()].getFileNameWithoutExtension(); };
    window->nextArrow().triggerClick();
    pump();
    check (presets.getCurrentName() == nameOf (0), "› with none in use loads the first preset");
    check (window->getLabel() == nameOf (0).toUpperCase(), "and the window shows its name");
    window->nextArrow().triggerClick();
    pump();
    check (presets.getCurrentName() == nameOf (1), "› loads the next");
    window->previousArrow().triggerClick();
    pump();
    check (presets.getCurrentName() == nameOf (0), "‹ the one before");
    window->previousArrow().triggerClick();
    pump();
    check (presets.getCurrentName().isEmpty() && window->getLabel() == "PRESETS", "before the first comes Init");
    window->previousArrow().triggerClick();
    pump();
    check (presets.getCurrentName() == nameOf (-1), "and before Init, the last");
    window->nextArrow().triggerClick();
    pump();
    check (presets.getCurrentName().isEmpty(), "after the last comes Init");
    check (approx (param (p, "stopTime"), 500.0f, 0.51f) && approx (param (p, "curve"), 0.5f), "  with the default sound");
    window->nextArrow().triggerClick();
    pump();
    check (presets.getCurrentName() == nameOf (0), "and after Init, the first");
    presets.loadInit();
    window->refresh();
    window->previousArrow().triggerClick();
    pump();
    check (presets.getCurrentName() == nameOf (-1), "‹ with none in use loads the last");

    presets.load (presets.fileFor ("Power Down"));
    window->refresh();
    check (window->getLabel() == "POWER DOWN", "it follows a preset loaded elsewhere");

    // The panel.
    window->nameKey().triggerClick();
    pump();
    auto* panel = window->getPanel();
    check (panel != nullptr && panel->getParentComponent() == editor.get() && panel->getBounds() == editor->getLocalBounds(),
           "the name opens the presets panel over the editor");
    if (panel == nullptr)
        return;
    const auto plate = panel->plateBounds();
    check (approx (plate.getWidth(), 270.0f) && approx (plate.getCentreX(), 180.0f) && plate.getY() >= (float) b.getBottom(),
           "a 270 px plate, centred, under the preset window");
    check (panel->getNumRows() == presets.getPresets().size() + 1 && panel->getRowName (0) == "Init",
           "it lists Init, then every preset");
    check (panel->isFactory (1) || panel->isFactory (2), "the factory ones are tagged");
    int currentRow = -1;
    for (int row = 0; row < panel->getNumRows(); ++row)
        if (panel->isRowCurrent (row))
            currentRow = row;
    check (currentRow > 0 && panel->getRowName (currentRow) == "Power Down", "the one in use is lit");

    panel->loadRow (0);
    check (presets.getCurrentName().isEmpty() && window->getPanel() == panel, "a click on Init loads it and keeps the panel open");
    check (! panel->isKeyEnabled (Zanders::PresetsPanel::Key::update) && ! panel->isKeyEnabled (Zanders::PresetsPanel::Key::remove),
           "UPDATE and DELETE are greyed out with no saved preset in use");
    panel->loadRow (2);
    check (presets.getCurrentName() == panel->getRowName (2) && panel->isKeyEnabled (Zanders::PresetsPanel::Key::remove),
           "a click on a preset loads it, and DELETE can act");
    panel->keyPressed (juce::KeyPress (juce::KeyPress::downKey));
    check (presets.getCurrentName() == panel->getRowName (3), "↓ loads the next one in the list");

    // SAVE AS asks for a name.
    setParam (p, "stopTime", 2500.0f);
    panel->pressKey (Zanders::PresetsPanel::Key::save);
    auto* naming = window->getNamePrompt();
    check (naming != nullptr && naming->getParentComponent() == editor.get(), "SAVE AS asks for a name over the panel");
    if (naming != nullptr)
    {
        naming->field().setText ("Tape Halt", true);
        pump();   // a text field tells of a change asynchronously
        check (naming->confirm().getButtonText() == "REPLACE", "it says REPLACE for a name that's taken");
        naming->field().setText (" init ", true);
        pump();
        check (! naming->confirm().isEnabled(), "it can't be saved as Init, the default sound");
        naming->field().setText ("Bridge Stop", true);
        pump();
        check (naming->confirm().getButtonText() == "SAVE" && naming->confirm().isEnabled(), "and SAVE for a new one");
        naming->confirm().triggerClick();
        pump();
        pump();
        check (window->getNamePrompt() == nullptr && presets.getCurrentName() == "Bridge Stop" && presets.fileFor ("Bridge Stop").existsAsFile(),
               "SAVE writes the preset and closes the prompt");
    }

    // DELETE asks first.
    panel->pressKey (Zanders::PresetsPanel::Key::remove);
    auto* deleting = window->getDeletePrompt();
    check (deleting != nullptr && deleting->getMessage() == "Delete \"Bridge Stop\" from your presets? This can't be undone.",
           "DELETE asks first, naming the preset");
    if (deleting != nullptr)
    {
        deleting->keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
        pump();
        pump();
        check (presets.fileFor ("Bridge Stop").existsAsFile(), "Escape keeps it");
        panel->pressKey (Zanders::PresetsPanel::Key::remove);
        if (auto* again = window->getDeletePrompt())
            again->confirm().triggerClick();
        pump();
        pump();
        check (! presets.fileFor ("Bridge Stop").existsAsFile() && presets.getCurrentName().isEmpty(), "DELETE removes it");
    }

    // An error is told over the editor, not in a window of its own.
    presets.loadInit();
    window->press (Zanders::PresetsPanel::Key::update);
    auto* message = window->getMessagePrompt();
    check (message != nullptr && message->getParentComponent() == editor.get()
             && message->getMessage() == "There's no saved preset to update.",
           "an error is shown over the editor");
    if (message != nullptr)
    {
        message->keyPressed (juce::KeyPress (juce::KeyPress::returnKey));
        pump();
        pump();
        check (window->getMessagePrompt() == nullptr && window->getPanel() == panel, "and OK closes it, leaving the panel");
    }

    // Paint everything once, in a host's size and twice that.
    for (const int width : { 360, 720 })
    {
        editor->setSize (width, width * 3 / 2);
        juce::Image image (juce::Image::ARGB, editor->getWidth(), editor->getHeight(), true, juce::SoftwareImageType());
        juce::Graphics g (image);
        editor->paintEntireComponent (g, true);
        check (image.getPixelAt (width / 2, width * 3 / 4).getAlpha() > 0, "the face with the panel open paints at " + std::to_string (width) + " px");
    }

    panel->keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
    pump();
    pump();
    check (window->getPanel() == nullptr, "Escape closes the panel");
}
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;

    const auto root = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("tapestop-preset-tests");
    root.deleteRecursively();
    const auto folder = root.getChildFile ("Presets");

    check (Zanders::PresetManager::defaultFolder ("TapeStop").getFullPathName().contains ("TapeStop"), "presets have a home folder");
    {
        TapeStopAudioProcessor p;
        p.getPresets().setFolder (folder);
        check (p.getPresets().getPresets().isEmpty() && p.getPresets().getCurrentName().isEmpty(), "there are none to start with");

        testFactoryPresets (p);
        testUserPresets (p, root);
        testStateWhileLoading (p);
        testEditor (p);
    }
    testFactoryRetry (root);
    testProToolsEditorSize (root.getChildFile ("SizePresets"));

    root.deleteRecursively();
    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
