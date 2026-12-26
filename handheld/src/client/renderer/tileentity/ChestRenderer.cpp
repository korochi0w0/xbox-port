#include "ChestRenderer.h"
#include "TileEntityRenderer.h"
#include "../gles.h"
#include "../../model/ChestModel.h"
#include "../../../world/level/tile/entity/ChestTileEntity.h"
#include "../../../world/level/tile/ChestTile.h"
#include "../../../util/Mth.h"
#include "../../../world/level/Level.h"


void ChestRenderer::render( TileEntity* entity, float x, float y, float z, float a )
{
	ChestTileEntity* chest = (ChestTileEntity*) entity;
	int data = 0;

	const int id = chest->level ? chest->level->getTile(chest->x, chest->y, chest->z) : 54;
	if (id != 54 && id != 146 && id != 130) return;
	if (chest->level) data = chest->level->getData(chest->x, chest->y, chest->z);

	ChestModel* model;
	//if (chest->e != NULL || chest->s != NULL) {
	//	//model = &largeChestModel;
	//	bindTexture("item/largechest.png");
	//} else
	{
		model = &chestModel;
		bindTexture(id == 146 ? "mob/java/chest_trapped.png" : id == 130 ? "mob/java/chest_ender.png" : "mob/java/chest_normal.png");
	}

	glPushMatrix2();
	glTranslatef2(x, y + 1, z + 1);
	glScalef2(1, -1, -1);

	glTranslatef2(0.5f, 0.5f, 0.5f);
	GLfloat rot = 0;
	if (data == 2) rot = 180;
	if (data == 3) rot = 0;
	if (data == 4) rot = 90;
	if (data == 5) rot = -90;

	glRotatef2(rot, 0, 1, 0);
	glTranslatef2(-0.5f, -0.5f, -0.5f);

	float open = chest->oOpenness + (chest->openness - chest->oOpenness) * a;

	open = 1 - open;
	open = 1 - open * open * open;

	model->lid.xRot = -(open * Mth::PI / 2);
	model->render();
	glPopMatrix2();
	glColor4f2(1, 1, 1, 1);
}
