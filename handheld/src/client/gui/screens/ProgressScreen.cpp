#include "ProgressScreen.h"
#ifdef XBOX
#include "../console/ConsoleGui.h"
#include "../../renderer/gles.h"
#include "../../../util/Mth.h"
#endif
#include "DisconnectionScreen.h"
#include "../Gui.h"
#include "../Font.h"
#include "../../Minecraft.h"
#include "../../renderer/Tesselator.h"
#include "../../../SharedConstants.h"
#include "../../renderer/Textures.h"

ProgressScreen::ProgressScreen()
:	ticks(0)
{
}

void ProgressScreen::render( int xm, int ym, float a )
{
	if (minecraft->isLevelGenerated()) {
#ifdef XBOX
		ConsoleGui::freeMenuTextures(minecraft);
#endif
		minecraft->setScreen(NULL);
		return;
	}

#ifdef XBOX
	{
		using namespace ConsoleGui;
		static const char* const TIPS[] = { "Hold {B} to throw away the whole stack in your hand.", "Shulker Boxes open away from what they stand on.", "Press {BACK} while you play to change the rules of the world.", "Every button can do something else: look under Controls.", "Never dig straight down!",
			"Feed two animals of a kind to breed them.", "A bed lets you sleep through the night and moves your spawn point.", "Sneaking keeps you from falling off edges.", "Creepers go off close to you. Hit them and step back.", "Torches keep monsters from appearing.",
			"Fifteen bookshelves around an Enchanting Table make the best offers.", "Water carries you down safely from any height.", "Obsidian is made where water meets still lava.", "Bones tame Wolves, raw fish tames Ocelots.", "Eat before your food runs out: only a full bar heals you." };
		const int COUNT = sizeof(TIPS) / sizeof(TIPS[0]);
		static int tip = -1;
		static float since = 0;
		static Page page;
		if (tip < 0 || getTimeS() - since > 8) { tip = tip < 0 ? (int)(getTimeS() * 7) % COUNT : (tip + 1) % COUNT; since = getTimeS(); page.set(minecraft, TIPS[tip], 252 - 20); }
		panorama(minecraft);
		logo(minecraft, width / 2, 24);
		const int travel = minecraft->getDimensionTravel(), stage = minecraft->getProgressStatusId();
		const char* title = travel == -1 ? "Entering the Nether" : travel == 1 ? "Entering The End" : travel == 0 ? "Returning to the Overworld" : "Initializing server";
		glPushMatrix2();
		glTranslatef2(width * 0.5f, 104, 0);
		glScalef2(1.5f, 1.5f, 1);
		centered(minecraft, title, 0, 0);
		glPopMatrix2();
		const int bw = 200, bx = (width - bw) / 2;
		text(minecraft, stage == 1 ? "Loading spawn area" : stage == 3 ? "Saving the world" : stage == 2 ? "Preparing" : "Finding Seed for the World Generator", bx, 124, 0xffffffff, true);
		rect((float)bx, 135, (float)bw, 6, 0xff707070);
		const int p = minecraft->progressStagePercentage;
		if (stage != 1 || p >= 0) rect((float)bx, 135, stage == 1 ? bw * Mth::clamp(p, 0, 100) / 100.0f : stage == 0 ? 0.0f : (float)bw, 6, 0xff20e010);
		const int o = (width - 252) / 2;
		slate(o, 166, 252, 38);
		page.draw(minecraft, o + 10, page.lines.size() > 1 ? 175 : 180, 30, 0, 0xffffffff, true, 232);
		sleepMs(15);
		return;
	}
#endif
	Tesselator& t = Tesselator::instance;
	renderBackground();

	minecraft->textures->loadAndBindTexture("gui/background.png");

	const float s = 32;
	t.begin();
	t.color(0x404040);
	t.vertexUV(0, (float)height, 0, 0, height / s);
	t.vertexUV((float)width, (float)height, 0, width / s, height / s);
	t.vertexUV((float)width, 0, 0, width / s, 0);
	t.vertexUV(0, 0, 0, 0, 0);
	t.draw();

	int i = minecraft->progressStagePercentage;

	if (i >= 0) {
		int w = 100;
		int h = 2;
		int x = width / 2 - w / 2;
		int y = height / 2 + 16;

		//printf("%d, %d - %d, %d\n", x, y, x + w, y + h);

		glDisable2(GL_TEXTURE_2D);
		t.begin();
		t.color(0x808080);
		t.vertex((float)x, (float)y, 0);
		t.vertex((float)x, (float)(y + h), 0);
		t.vertex((float)(x + w), (float)(y + h), 0);
		t.vertex((float)(x + w), (float)y, 0);

		t.color(0x80ff80);
		t.vertex((float)x, (float)y, 0);
		t.vertex((float)x, (float)(y + h), 0);
		t.vertex((float)(x + i), (float)(y + h), 0);
		t.vertex((float)(x + i), (float)y, 0);
		t.draw();
		glEnable2(GL_TEXTURE_2D);
	}

    glEnable2(GL_BLEND);

	const char* title = "Generating world";
	if (minecraft->getDimensionTravel() == -1) title = "Entering the Nether";
	if (minecraft->getDimensionTravel() == 1)  title = "Entering the End";
	if (minecraft->getDimensionTravel() == 0)  title = "Returning to the Overworld";
	minecraft->font->drawShadow(title, (float)((width - minecraft->font->width(title)) / 2), (float)(height / 2 - 4 - 16), 0xffffff);

	const char* status = minecraft->getProgressMessage();
	const int progressWidth = minecraft->font->width(status);
	const int progressLeft  = (width - progressWidth) / 2;
	const int progressY = height / 2 - 4 + 8;
	minecraft->font->drawShadow(status, (float)progressLeft, (float)progressY, 0xffffff);

#if APPLE_DEMO_PROMOTION
	drawCenteredString(minecraft->font, "This demonstration version", width/2, progressY + 36, 0xffffff);
    drawCenteredString(minecraft->font, "does not allow saving games", width/2, progressY + 46, 0xffffff);
#endif
    
	// If we're locating the server, show our famous spinner!
	bool isLocating = (minecraft->getProgressStatusId() == 0);
	if (isLocating) {
		const int spinnerX = progressLeft + progressWidth + 6;
		static const char* spinnerTexts[] = {"-", "\\", "|", "/"};
		int n = ((int)(5.5f * getTimeS()) % 4);
		drawCenteredString(minecraft->font, spinnerTexts[n], spinnerX, progressY, 0xffffffff);
	}

    glDisable2(GL_BLEND);
	sleepMs(50);
}

bool ProgressScreen::isInGameScreen() { return false; }

void ProgressScreen::tick() {
	// After 10 seconds of not connecting -> write an error message and go back
	if (++ticks == 10 * SharedConstants::TicksPerSecond && minecraft->getProgressStatusId() == 0) {
		minecraft->setScreen( new DisconnectionScreen("Could not connect to server. Try again.") );
	}
}
