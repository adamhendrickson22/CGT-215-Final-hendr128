#include <iostream>
#include <SFML/Graphics.hpp>
#include <SFPhysics.h>
#include <SFML/Audio.hpp>
#include <vector>
#include <random>

using namespace std;
using namespace sf;
using namespace sfp;

const float SCREEN_X = 1280;
const float SCREEN_Y = 720;
const float WORLD_X = 4000;
const float WORLD_Y = 600;
const float UI_HEIGHT = 120;
const float SHIP_SPEED = 0.5f;
const float SHIP_ACCELERATION = 0.001f;
const float BULLET_SPEED = 1.2f;
const float MAX_BULLET_X = SCREEN_X / 2.0f + 50.0f;
const float MIN_SPAWN_X = 50;
const float MAX_SPAWN_X = WORLD_X - 50;
const float MIN_SPAWN_Y = UI_HEIGHT + (WORLD_Y / 5);
const float MAX_SPAWN_Y = SCREEN_Y - (WORLD_Y / 5);

PhysicsSprite* createPhysicsSprite(string, Vector2f, Vector2f);
void setPhysicsSprite(PhysicsSprite&, string, Vector2f, Vector2f);
void createBullet(float);
void loadTex(Texture&, string);
void handleInputs(PhysicsSprite*, long);
void wrapObject(PhysicsShape&, float);
void spawnLander();
void moveAliens();

RenderWindow window(VideoMode(SCREEN_X, SCREEN_Y), "Defender");
View camera(FloatRect(0.0f, 0.0f, SCREEN_X, SCREEN_Y));
World world(Vector2f(0, 0));
int score = 0;

PhysicsSprite* ship;
bool canShoot = false;

int numAliens = 0;
PhysicsShapeList<PhysicsSprite> aliens;
PhysicsShapeList<PhysicsRectangle> alienBullets;
PhysicsShapeList<PhysicsRectangle> shipBullets;

int main()
{
    Font fnt;
    if (!fnt.loadFromFile("assets/pixeloperator.ttf")) {
        cout << "Could not load font." << endl;
    }

    Text scoreText;
    scoreText.setFont(fnt);
    scoreText.setPosition(50, UI_HEIGHT / 2);

    ship = createPhysicsSprite("assets/ship.png", Vector2f(SCREEN_X / 2, WORLD_Y / 2), Vector2f(0, 0));

    Clock clock;
    Time lastTime = clock.getElapsedTime();
    long alienMS = 0;

    while (true) {
        Time currentTime = clock.getElapsedTime();
        Time deltaTime = currentTime - lastTime;
        long deltaMS = deltaTime.asMilliseconds();

        // Update loop
        if (deltaMS > 9) {
            lastTime = currentTime;
            alienMS += deltaMS;

            handleInputs(ship, deltaMS);
            world.UpdatePhysics(deltaMS);

            moveAliens();

            camera.setCenter(ship->getCenter().x, WORLD_Y / 2);
            window.setView(camera);

            aliens.DoRemovals();
            shipBullets.DoRemovals();
            alienBullets.DoRemovals();

            window.clear();
            window.draw(*ship);

            float shipX = ship->getCenter().x;
            for (PhysicsSprite& a : aliens) {
                window.draw(a);
                wrapObject(a, shipX);
            }

            for (PhysicsRectangle& b : shipBullets) {
                if (std::abs(b.getCenter().x - shipX) > MAX_BULLET_X) {
                    world.RemovePhysicsBody(b);
                    shipBullets.QueueRemove(b);
                }
                
                window.draw(b);
                wrapObject(b, shipX);
            }

            for (PhysicsRectangle& b : alienBullets) {
                float objX = b.getCenter().x;
                float objY = b.getCenter().y;
                if (std::abs(objX - shipX) > MAX_BULLET_X) {
                    world.RemovePhysicsBody(b);
                    shipBullets.QueueRemove(b);
                }
                else if (objY < UI_HEIGHT || objY > SCREEN_Y) {
                    world.RemovePhysicsBody(b);
                    shipBullets.QueueRemove(b);
                }

                window.draw(b);
                wrapObject(b, shipX);
            }

            window.setView(window.getDefaultView());
            scoreText.setString("SCORE: " + std::to_string(score));
            window.draw(scoreText);

            window.display();
        }

        if (alienMS > 2000) {
            alienMS = 0;

            if (numAliens < 20) {
                spawnLander();
                numAliens++;
            }
        }
    }
}

Vector2f randomVector2f(float minX, float maxX, float minY, float maxY) {
   
    static std::random_device rd;
    static std::mt19937 gen(rd());

    std::uniform_real_distribution<float> distX(minX, maxX);
    std::uniform_real_distribution<float> distY(minY, maxY);

    return Vector2f(distX(gen), distY(gen));
}

void spawnLander() {
    PhysicsSprite& lander = aliens.Create();

    Vector2f position = randomVector2f(MIN_SPAWN_X, MAX_SPAWN_X, MIN_SPAWN_Y, MAX_SPAWN_Y);
    Vector2f velocity = randomVector2f(-0.5f, 0.5f, -0.5f, 0.5f);

    setPhysicsSprite(lander, "assets/lander.png", position, velocity);
    std::cout << "Creating lander";
}

void moveAliens() {
    for (PhysicsSprite& obj : aliens) {
        Vector2f position = obj.getCenter();
        if (position.y < MIN_SPAWN_Y || position.y > MAX_SPAWN_Y) {
            Vector2f vel = Vector2f(obj.getVelocity().x, -obj.getVelocity().y);
            obj.setVelocity(vel);
        }
    }
}

void setPhysicsSprite(PhysicsSprite& obj, string spriteFile, Vector2f center, Vector2f velocity) {
    Texture* tex = new Texture();
    loadTex(*tex, spriteFile);
    obj.setTexture(*tex);

    Vector2u texSize = tex->getSize();
    obj.setOrigin(texSize.x / 2.0f, texSize.y / 2.0f);

    // Increase the scale so the pixel art isn't tiny
    float scale = 4.0f;
    obj.setScale(Vector2f(scale, scale));
    obj.setSize(Vector2f(texSize.x * scale, texSize.y * scale));

    obj.setCenter(center);
    obj.setVelocity(velocity);
    world.AddPhysicsBody(obj);
}


PhysicsSprite* createPhysicsSprite(string spriteFile, Vector2f center, Vector2f velocity) {
    PhysicsSprite* obj = new PhysicsSprite();
    Texture* tex = new Texture();
    loadTex(*tex, spriteFile);
    obj->setTexture(*tex);

    Vector2u texSize = tex->getSize();
    obj->setOrigin(texSize.x / 2.0f, texSize.y / 2.0f);

    obj->setScale(Vector2f(4.0f, 4.0f));
    obj->setCenter(center);
    obj->setVelocity(velocity);
    world.AddPhysicsBody(*obj);
    return obj;
}

void wrapObject(PhysicsShape& obj, float shipX) {
    Vector2f pos = obj.getCenter();
    float x = pos.x - shipX;

    // If the object is more than half a world to the right, move it to the left side
    if (x > WORLD_X / 2.0f) {
        pos.x -= WORLD_X;
        obj.setCenter(pos);
    }
    // If the object is more than half a world to the left, move it to the right side
    else if (x < -WORLD_X / 2.0f) {
        pos.x += WORLD_X;
        obj.setCenter(pos);
    }
}

void handleInputs(PhysicsSprite* ship, long deltaMS) {
    Vector2f vel = ship->getVelocity();

    // Horizontal movement
    if (Keyboard::isKeyPressed(Keyboard::D)) {
        vel.x += SHIP_ACCELERATION * deltaMS;
    }
    else if (Keyboard::isKeyPressed(Keyboard::A)) {
        vel.x -= SHIP_ACCELERATION * deltaMS;
    }

    if (vel.x > SHIP_SPEED) vel.x = SHIP_SPEED;
    if (vel.x < -SHIP_SPEED) vel.x = -SHIP_SPEED;

    ship->setVelocity(vel);

    // Flip sprite on velocity sign change
    Vector2f scale = ship->getScale();
    float absScaleX = std::abs(scale.x);
    if (vel.x > 0.0f) {
        ship->setScale(absScaleX, scale.y);
    }
    else if (vel.x < 0.0f) {
        ship->setScale(-absScaleX, scale.y);
    }

    // Vertical movement
    float halfY = ship->getGlobalBounds().height / 2.0f;
    if (Keyboard::isKeyPressed(Keyboard::W)) {
        Vector2f newPos(ship->getCenter());
        newPos.y = newPos.y - (SHIP_SPEED * deltaMS);

        if (newPos.y < UI_HEIGHT - halfY) {
            newPos.y = UI_HEIGHT - halfY;
        }

        ship->setCenter(newPos);
    }
    else if (Keyboard::isKeyPressed(Keyboard::S)) {
        Vector2f newPos(ship->getCenter());
        newPos.y = newPos.y + (SHIP_SPEED * deltaMS);

        if (newPos.y > SCREEN_Y - 3 * halfY) {
            newPos.y = SCREEN_Y - 3 * halfY;
        }

        ship->setCenter(newPos);
    }

    // Shoot
    bool space = Keyboard::isKeyPressed(Keyboard::Space);
    if (space && !canShoot) {
        float direction = (vel.x >= 0.0f) ? 1.0f : -1.0f;
        createBullet(direction);
    }

    canShoot = space; // Only shoot once this frame
}

void createBullet(float direction) {
    PhysicsRectangle& bullet = shipBullets.Create();

    bullet.onCollision = [&bullet]
    (PhysicsBodyCollisionResult result) {
        for (PhysicsSprite& a : aliens) {
            if (result.object2 == a)
            {
                world.RemovePhysicsBody(a);
                aliens.QueueRemove(a);
                numAliens--;
                score += 100;

                world.RemovePhysicsBody(bullet);
                shipBullets.QueueRemove(bullet);
                break;
            }
        }
    };

    bullet.setSize(Vector2f(30.0f, 4.0f));
    bullet.setFillColor(Color::Green);
    bullet.setCenter(ship->getCenter());
    bullet.setVelocity(Vector2f(direction * BULLET_SPEED, 0.0f));
    world.AddPhysicsBody(bullet);
}

void createAlienBullet(float direction) {
    PhysicsRectangle& bullet = shipBullets.Create();

    bullet.onCollision = [&bullet]
    (PhysicsBodyCollisionResult result) {
        for (PhysicsSprite& a : aliens) {
            if (result.object2 == a)
            {
                world.RemovePhysicsBody(a);
                aliens.QueueRemove(a);
                numAliens--;
                score += 100;

                world.RemovePhysicsBody(bullet);
                shipBullets.QueueRemove(bullet);
                break;
            }
        }
        };

    bullet.setSize(Vector2f(30.0f, 4.0f));
    bullet.setFillColor(Color::Green);
    bullet.setCenter(ship->getCenter());
    bullet.setVelocity(Vector2f(direction * BULLET_SPEED, 0.0f));
    world.AddPhysicsBody(bullet);
}

// Helper to load a texture
void loadTex(Texture& tex, string filename) {
    if (!tex.loadFromFile(filename)) {
        cout << "Could not load " << filename << endl;
    }
}