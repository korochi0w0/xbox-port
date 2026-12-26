#include "HumanoidMobRenderer.h"
#include "EntityRenderDispatcher.h"
#include "MoreRenderers.h"
#include "../ItemInHandRenderer.h"
#include "../TileRenderer.h"
#include "../../model/HumanoidModel.h"
#include "../../../world/level/tile/Tile.h"
#include "../../../world/entity/player/Player.h"
#include "../../../world/entity/player/Inventory.h"
#include "../../../world/item/ItemInstance.h"
#include "../../../world/item/Item.h"
#include "../../../world/item/BowItem.h"

HumanoidMobRenderer::HumanoidMobRenderer(HumanoidModel* humanoidModel, float shadow)
:	super(humanoidModel, shadow),
	humanoidModel(humanoidModel)
{
}

void HumanoidMobRenderer::renderHand() {
	humanoidModel->attackTime = 0;
	humanoidModel->setupAnim(0, 0, 0, 0, 0, 1 / 16.0f);

	//@attn @cuberender @enableClientState @vertexarray
	glEnableClientState2(GL_VERTEX_ARRAY);
	glEnableClientState2(GL_TEXTURE_COORD_ARRAY);
	//glEnableClientState2(GL_COLOR_ARRAY); 
	humanoidModel->arm0.render(1 / 16.0f);
	glDisableClientState2(GL_VERTEX_ARRAY);
	glDisableClientState2(GL_TEXTURE_COORD_ARRAY);
	//glDisableClientState2(GL_COLOR_ARRAY); 
}

void HumanoidMobRenderer::additionalRendering(Mob* mob, float a) {
	ItemInstance* item = mob->getCarriedItem();
	if (item != NULL && item->count > 0) {
		glPushMatrix2();
		humanoidModel->arm0.translateTo(1 / 16.0f);
		// the hand of Java Edition's figures
		glRotatef2(-90, 1, 0, 0);
		glRotatef2(180, 0, 1, 0);
		glTranslatef2(1 / 16.0f, 0.125f, -0.625f);
		entityRenderDispatcher->itemInHandRenderer->renderHeld(mob, item, ItemInHandRenderer::THIRD);
		glPopMatrix2();
	}
}

void HumanoidMobRenderer::render( Entity* mob_, float x, float y, float z, float rot, float a ) {
	Mob* mob = (Mob*)mob_;
	ItemInstance* carriedItem = mob->getCarriedItem();
	if(carriedItem != NULL)
		humanoidModel->holdingRightHand = true;

	humanoidModel->sneaking = mob->isSneaking();

	super::render(mob_, x, y, z, rot, a);
	humanoidModel->holdingRightHand = false;
}
