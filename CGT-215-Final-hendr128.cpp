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
const float POWERED_SPEED = 0.75f;
const float SHIP_ACCELERATION = 0.001f;
const float BULLET_SPEED = 1.2f;
const float BULLET_HEIGHT = 5.0f;
const float BULLET_WIDTH = 50.0f;
const float MAX_BULLET_X = SCREEN_X / 2.0f + 50.0f;
const float MIN_SPAWN_X = 50;
const float MAX_SPAWN_X = WORLD_X - 50;
const float MIN_SPAWN_Y = UI_HEIGHT + (WORLD_Y / 5);
const float MAX_SPAWN_Y = SCREEN_Y - (WORLD_Y / 5);
const float MAX_ALIENS = 20;
const float MAX_ITEMS = 3;
const float ALIEN_BULLET_SPEED = 0.001f;
const float AGGRO_DISTANCE = 500.0f;
const float MAP_WIDTH = 500.0f;
const float MAP_HEIGHT = 100.0f;
const float MAP_X = (SCREEN_X - MAP_WIDTH) / 2.0f;
const float MAP_Y = (UI_HEIGHT - MAP_HEIGHT) / 2.0f;
const float DOT_SCALE = 5.0f;
const float BACKGROUND_Y = SCREEN_Y - WORLD_Y;
const float TRAIL_SIZE = 5.0f;
const float MAX_TRAIL_SIZE = 15.0f;

PhysicsSprite* createPhysicsSprite(string, Vector2f, Vector2f);
Vector2f getTextSize(Text);
void setPhysicsSprite(PhysicsSprite&, string, Vector2f, Vector2f);
void createAlienBullet(PhysicsSprite&);
PhysicsRectangle& createBullet(float);
void loadTex(Texture&, string);
void handleInputs(PhysicsSprite*, long);
void wrapObject(PhysicsShape&, float);
void spawnLander();
void spawnMutant();
void moveAliens();
void drawMapDot(RectangleShape&, Vector2f, Color);
void moveBackgrounds(RectangleShape&, RectangleShape&, float);
void resetShip();
void spawnItem(Vector2f);
void givePowerUp();
void tripleShoot(float);
void drawTrail();
bool isDestroyed(PhysicsSprite*);

// Game variables
RenderWindow window(VideoMode(SCREEN_X, SCREEN_Y), "Defender");
View camera(FloatRect(0.0f, 0.0f, SCREEN_X, SCREEN_Y));
World world(Vector2f(0, 0));
int score = 0;
int lives = 3;
int numAliens = 0;
int numItems = 0;

// Ship variables
PhysicsSprite* ship;
bool canShoot = false;
bool shootUp = false;
bool speedUp = false;
bool tripleShot = false;
long powerupMS = 0;

// Object lists
PhysicsShapeList<PhysicsSprite> landers;
PhysicsShapeList<PhysicsSprite> mutants;
PhysicsShapeList<PhysicsSprite> alienBullets;
PhysicsShapeList<PhysicsRectangle> shipBullets;
PhysicsShapeList<PhysicsSprite> items;
PhysicsShapeList<PhysicsRectangle> shipTrail;
vector<PhysicsSprite*> destroyedAliens;

// Load and create the hit sound effect
Sound shootSound;
Sound alienDieSound;
Sound powerupSound;
Sound dieSound;
bool deathPlayed = false;

int main()
{
    Font fnt;
    if (!fnt.loadFromFile("assets/pixeloperator.ttf")) {
        cout << "Could not load font." << endl;
    }

    SoundBuffer shootBuffer;
    if (!shootBuffer.loadFromFile("assets/fighter-shoot.ogg")) {
        cout << "Could not load assets/fighter-shoot.ogg";
        exit(5);
    }
    shootSound.setBuffer(shootBuffer);

    SoundBuffer alienBuffer;
    if (!alienBuffer.loadFromFile("assets/alien-die.ogg")) {
        cout << "Could not load assets/alien-die.ogg";
        exit(5);
    }
    alienDieSound.setBuffer(alienBuffer);

    SoundBuffer powerupBuffer;
    if (!powerupBuffer.loadFromFile("assets/power-up.ogg")) {
        cout << "Could not load assets/alien-die.ogg";
        exit(5);
    }
    powerupSound.setBuffer(powerupBuffer);

    SoundBuffer dieBuffer;
    if (!dieBuffer.loadFromFile("assets/fighter-explode.ogg")) {
        cout << "Could not load assets/alien-die.ogg";
        exit(5);
    }
    dieSound.setBuffer(dieBuffer);

    // Score text box
    Text scoreText;
    scoreText.setFont(fnt);
    Vector2f scoreSize = getTextSize(scoreText);
    scoreText.setPosition(50 - (scoreSize.x / 2), UI_HEIGHT / 2 - (scoreSize.y / 2));

    // Lives text box
    Text livesText;
    livesText.setFont(fnt);
    Vector2f livesSize = getTextSize(livesText);
    livesText.setPosition(SCREEN_X - 150 - (livesSize.x / 2), UI_HEIGHT / 2 - (livesSize.y / 2));

    // Outer border for the minimap
    RectangleShape mapBorder(Vector2f(MAP_WIDTH, MAP_HEIGHT));
    mapBorder.setPosition(MAP_X, MAP_Y);
    mapBorder.setFillColor(Color::Transparent);
    mapBorder.setOutlineThickness(2.0f);

    // Inner rectangle of the minimap
    float camWidth = MAP_WIDTH * (SCREEN_X / WORLD_X);
    float camX = MAP_X + (MAP_WIDTH - camWidth) / 2.0f;
    RectangleShape mapCam(Vector2f(camWidth, MAP_HEIGHT));
    mapCam.setFillColor(Color::Transparent);
    mapCam.setOutlineColor(Color::Yellow);
    mapCam.setOutlineThickness(2.0f);
    mapCam.setPosition(camX, MAP_Y);

    // Create background sprites
    Texture bgTexture;
    loadTex(bgTexture, "assets/background.png");

    // Background one for wrapping
    RectangleShape bgOne(Vector2f(MAP_WIDTH / 2, MAP_HEIGHT / 2));
    bgOne.setPosition(Vector2f(0, BACKGROUND_Y));
    bgOne.setTexture(&bgTexture);
    bgOne.setScale(Vector2f(8.0f, 8.0f));

    // Background two for wrapping
    RectangleShape bgTwo(Vector2f(MAP_WIDTH / 2, MAP_HEIGHT / 2));
    bgTwo.setPosition(Vector2f(0, BACKGROUND_Y));
    bgTwo.setTexture(&bgTexture);
    bgTwo.setScale(Vector2f(8.0f, 8.0f));

    // Create the game start text
    Text startText;
    startText.setFont(fnt);
    startText.setString("PRESS SPACE");

    Vector2f sz = getTextSize(startText);
    startText.setPosition(SCREEN_X / 2 - (sz.x / 2), UI_HEIGHT + (WORLD_Y / 2) - (sz.y / 2));

    // Create the ship
    ship = createPhysicsSprite("assets/ship.png", Vector2f(SCREEN_X / 2, WORLD_Y / 2), Vector2f(0, 0));

    // Initialize clock and global game times
    Clock clock;
    Time lastTime = clock.getElapsedTime();
    long alienMS = 0;
    long shootMS = 0;

    bool gameOver = false;

    while (true) {
        Time currentTime = clock.getElapsedTime();
        Time deltaTime = currentTime - lastTime;
        long deltaMS = deltaTime.asMilliseconds();

        if (deltaMS > 9) {
            lastTime = currentTime;

            window.clear();
            world.UpdatePhysics(deltaMS);

            camera.setCenter(ship->getCenter().x, WORLD_Y / 2);
            window.setView(camera);

            ship->setVelocity(Vector2f(SHIP_SPEED, 0));

            drawTrail();

            for (PhysicsRectangle& r : shipTrail) {
                Vector2f size = r.getSize();
                float grow = 0.15f;
                size.x += grow;
                size.y += grow;

                if (size.x < MAX_TRAIL_SIZE || size.y < MAX_TRAIL_SIZE) {
                    r.setSize(size);
                }
                else {
                    shipTrail.QueueRemove(r);
                }

                window.draw(r);
            }

            window.draw(*ship);
            window.draw(bgOne);
            window.draw(bgTwo);
            moveBackgrounds(bgOne, bgTwo, ship->getCenter().x);

            shipTrail.DoRemovals();

            // Set camera for UI
            window.setView(window.getDefaultView());

            window.draw(startText);
            window.display();
        }

        // Space to play again
        if (Keyboard::isKeyPressed(Keyboard::Space)) {
            break;
        }
    }

    while (true) {
        while (!gameOver) {
            gameOver = lives < 1;

            // Update times
            Time currentTime = clock.getElapsedTime();
            Time deltaTime = currentTime - lastTime;
            long deltaMS = deltaTime.asMilliseconds();

            // Update loop
            if (deltaMS > 9) {
                lastTime = currentTime;
                alienMS += deltaMS;
                shootMS += deltaMS;

                // Decrease the ship's power up time
                if (powerupMS > 0) {
                    powerupMS -= deltaMS;
                }
                else {
                    powerupMS = 0;
                    resetShip();
                }

                handleInputs(ship, deltaMS);
                moveAliens();
                world.UpdatePhysics(deltaMS);

                // Set the camera on the ship and set the view
                camera.setCenter(ship->getCenter().x, WORLD_Y / 2);
                window.setView(camera);

                // Remove any objects
                landers.DoRemovals();
                mutants.DoRemovals();
                shipBullets.DoRemovals();
                alienBullets.DoRemovals();
                items.DoRemovals();
                shipTrail.DoRemovals();
                destroyedAliens.clear();

                window.clear();
                window.draw(bgOne);
                window.draw(bgTwo);

                for (PhysicsRectangle& r : shipTrail) {
                    Vector2f size = r.getSize();
                    float grow = 0.15f;
                    size.x += grow;
                    size.y += grow;

                    if (size.x < MAX_TRAIL_SIZE || size.y < MAX_TRAIL_SIZE) {
                        r.setSize(size);
                    }
                    else {
                        shipTrail.QueueRemove(r);
                    }

                    window.draw(r);
                }

                window.draw(*ship);
                float shipX = ship->getCenter().x;

                moveBackgrounds(bgOne, bgTwo, ship->getCenter().x);

                // Draw all object lists
                for (PhysicsSprite& l : landers) {
                    window.draw(l);
                    wrapObject(l, shipX);
                }

                for (PhysicsSprite& m : mutants) {
                    window.draw(m);
                    wrapObject(m, shipX);
                }

                // Draw bullets and remove any that go off the screen
                for (PhysicsRectangle& b : shipBullets) {
                    window.draw(b);
                    wrapObject(b, shipX);

                    if (std::abs(b.getCenter().x - shipX) > MAX_BULLET_X) {
                        world.RemovePhysicsBody(b);
                        shipBullets.QueueRemove(b);
                    }
                }

                for (PhysicsSprite& b : alienBullets) {
                    window.draw(b);
                    wrapObject(b, shipX);

                    float objX = b.getCenter().x;
                    float objY = b.getCenter().y;
                    if (std::abs(objX - shipX) > MAX_BULLET_X) {
                        world.RemovePhysicsBody(b);
                        alienBullets.QueueRemove(b);
                    }
                    else if (objY < UI_HEIGHT || objY > SCREEN_Y) {
                        world.RemovePhysicsBody(b);
                        alienBullets.QueueRemove(b);
                    }
                }

                for (PhysicsSprite& i : items) {
                    window.draw(i);
                    wrapObject(i, shipX);
                }

                // Set camera for UI
                window.setView(window.getDefaultView());

                // Set the score text
                scoreText.setString("SCORE: " + std::to_string(score));
                livesText.setString("LIVES: " + std::to_string(lives));
                window.draw(scoreText);
                window.draw(livesText);

                // Draw the map
                window.draw(mapBorder);
                window.draw(mapCam);

                // Draw the map dots
                drawMapDot(mapBorder, ship->getCenter(), Color::White);
                for (PhysicsSprite& l : landers) drawMapDot(mapBorder, l.getCenter(), Color::Blue);
                for (PhysicsSprite& m : mutants) drawMapDot(mapBorder, m.getCenter(), Color::Blue);
                for (PhysicsSprite& b : alienBullets) drawMapDot(mapBorder, b.getCenter(), Color::Red);
                for (PhysicsRectangle& b : shipBullets) drawMapDot(mapBorder, b.getCenter(), Color::Green);
                for (PhysicsSprite& i : items) drawMapDot(mapBorder, i.getCenter(), Color::Yellow);

                window.display();
            }

            // Alien shoot timer
            if (shootMS > 300) {
                shootMS = 0;

                // Landers shoot
                for (PhysicsSprite& l : landers) {
                    Vector2f diff = l.getCenter() - ship->getCenter();
                    if (std::abs(diff.x) < AGGRO_DISTANCE && std::abs(diff.y) < AGGRO_DISTANCE &&
                        rand() % 100 < 35) {
                        createAlienBullet(l);
                    }
                }

                // Mutants shoot
                for (PhysicsSprite& m : mutants) {
                    Vector2f diff = m.getCenter() - ship->getCenter();
                    if (std::abs(diff.x) < AGGRO_DISTANCE && std::abs(diff.y) < AGGRO_DISTANCE &&
                        rand() % 100 < 35) {
                        createAlienBullet(m);
                    }
                }
            }

            // Alien spawn timer
            if (alienMS > 2000) {
                alienMS = 0;

                if (numAliens < MAX_ALIENS) {
                    int r = rand() % 2;
                    if (r == 0) spawnLander();
                    else spawnMutant();
                    numAliens++;
                }
            }
        }

        while (gameOver) {
            // Draw the game over text
            Text gameOverText;
            gameOverText.setFont(fnt);
            gameOverText.setString("GAME OVER");
            
            Vector2f sz = getTextSize(gameOverText);
            gameOverText.setPosition(SCREEN_X / 2 - (sz.x / 2), (SCREEN_Y / 2) - (sz.y / 2));
            window.clear();
            window.draw(gameOverText);
            window.display();

            // Space to play again
            if (Keyboard::isKeyPressed(Keyboard::Space)) {

                // Clear everything from the window
                for (auto& l : landers) {
                    world.RemovePhysicsBody(l);
                    landers.QueueRemove(l);
                }

                for (auto& m : mutants) {
                    world.RemovePhysicsBody(m);
                    mutants.QueueRemove(m);
                }

                for (auto& b : shipBullets) {
                    world.RemovePhysicsBody(b);
                    shipBullets.QueueRemove(b);
                }

                for (auto& b : alienBullets) {
                    world.RemovePhysicsBody(b);
                    alienBullets.QueueRemove(b);
                }

                for (auto& i : items) {
                    world.RemovePhysicsBody(i);
                    items.QueueRemove(i);
                }

                landers.DoRemovals();
                mutants.DoRemovals();
                shipBullets.DoRemovals();
                alienBullets.DoRemovals();
                items.DoRemovals();
                shipTrail.DoRemovals();
                destroyedAliens.clear();

                numAliens = 0;
                numItems = 0;

                resetShip();
                ship->setCenter(Vector2f(WORLD_X / 2, WORLD_Y / 2));

                score = 0;
                lives = 3;
                gameOver = false;
            }
        }
    }
}

// Return a random Vector2f
Vector2f randomVector2f(float minX, float maxX, float minY, float maxY) {   
    static std::random_device rd;
    static std::mt19937 gen(rd());

    std::uniform_real_distribution<float> distX(minX, maxX);
    std::uniform_real_distribution<float> distY(minY, maxY);

    return Vector2f(distX(gen), distY(gen));
}

// Spawn a lander alien
void spawnLander() {
    PhysicsSprite& lander = landers.Create();

    lander.onCollision = [hit = false, &lander]
    (PhysicsBodyCollisionResult result) mutable {
        if (hit == true) return;

        if (result.object2 == *ship)
        {
            hit = true;
            alienDieSound.play();
            dieSound.play();
            lives--;
            numAliens--;
            world.RemovePhysicsBody(lander);
            landers.QueueRemove(lander);
            return;
        }
        };

    // Initialize the object with a random position and velocity
    Vector2f position = randomVector2f(MIN_SPAWN_X, MAX_SPAWN_X, MIN_SPAWN_Y, MAX_SPAWN_Y);
    Vector2f velocity = randomVector2f(-0.25f, 0.25f, -0.25f, 0.25f);
    setPhysicsSprite(lander, "assets/lander.png", position, velocity);
    std::cout << "Spawning lander" << endl;
}

void spawnMutant() {
    PhysicsSprite& mutant = mutants.Create();

    mutant.onCollision = [hit = false, &mutant]
    (PhysicsBodyCollisionResult result) mutable {
        if (hit == true) return;

        if (result.object2 == *ship)
        {
            hit = true;
            alienDieSound.play();
            dieSound.play();
            lives--;
            numAliens--;
            world.RemovePhysicsBody(mutant);
            mutants.QueueRemove(mutant);
            return;
        }
        };
    
    // Initialize the object with a random position and velocity
    // Mutants spawn closer to the top or bottom edge
    Vector2f position;
    int r = rand() % 2;
    if (r == 0) position = randomVector2f(MIN_SPAWN_X, MAX_SPAWN_X, MIN_SPAWN_Y, MIN_SPAWN_Y + 100);
    else position = randomVector2f(MIN_SPAWN_X, MAX_SPAWN_X, MAX_SPAWN_Y - 100, MAX_SPAWN_Y);
    Vector2f velocity = randomVector2f(-0.1f, 0.1f, -0.05f, 0.05f);

    setPhysicsSprite(mutant, "assets/mutant.png", position, velocity);
    std::cout << "Spawning mutant" << endl;
}

// Spawn an item
void spawnItem(Vector2f position) {
    PhysicsSprite& item = items.Create();

    item.onCollision = [hit = false, &item]
    (PhysicsBodyCollisionResult result) mutable {
        if (hit == true) return;

        if (result.object2 == *ship) {
            hit = true;
            numItems--;
            givePowerUp();

            world.RemovePhysicsBody(item);
            items.QueueRemove(item);
            return;
        }
        };

    setPhysicsSprite(item, "assets/item.png", position, Vector2f(0, 0));
    item.setStatic(true);

    numItems++;
    std::cout << "Spawning item" << endl;
}

// Give the player a random power up
void givePowerUp() {
    int r = rand() % 3;

    if (r == 0) {
        speedUp = true;
        std::cout << "Speed up" << endl;
    }
    else if (r == 1) {
        shootUp = true;
        std::cout << "Shoot up" << endl;
    }
    else {
        tripleShot = true;
        std::cout << "Triple shot" << endl;
    }

    powerupSound.play();
    powerupMS = 7000;
    score += 500;
}

// Reset the ship powerups
void resetShip() {
    speedUp = false;
    shootUp = false;
    tripleShot = false;
}

// Flip y velocity if the aliens go over the top or bottom edge
void moveAliens() {
    for (PhysicsSprite& obj : landers) {
        Vector2f position = obj.getCenter();
        if (position.y < MIN_SPAWN_Y || position.y > MAX_SPAWN_Y) {
            Vector2f vel = Vector2f(obj.getVelocity().x, -obj.getVelocity().y);
            vel.x = std::clamp(vel.x, -0.25f, 0.25f);
            vel.y = std::clamp(vel.y, -0.25f, 0.25f);
            obj.setVelocity(vel);
        }
    }

    for (PhysicsSprite& obj : mutants) {
        Vector2f position = obj.getCenter();
        if (position.y < MIN_SPAWN_Y || position.y > MAX_SPAWN_Y) {
            Vector2f vel = Vector2f(obj.getVelocity().x, -obj.getVelocity().y);
            vel.x = std::clamp(vel.x, -0.25f, 0.25f);
            vel.y = std::clamp(vel.y, -0.25f, 0.25f);
            obj.setVelocity(vel);
        }
    }
}

// Set a physics sprite created from a PhysicsShapeList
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

// Initialize a physics sprite object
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

// Wrap objects around the world based on the ship position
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

// User inputs
void handleInputs(PhysicsSprite* ship, long deltaMS) {
    Vector2f vel = ship->getVelocity();

    // Horizontal movement
    if (Keyboard::isKeyPressed(Keyboard::D)) {
        vel.x += SHIP_ACCELERATION * deltaMS;
        drawTrail();
    }
    else if (Keyboard::isKeyPressed(Keyboard::A)) {
        vel.x -= SHIP_ACCELERATION * deltaMS;
        drawTrail();
    }

    // Set the ship's speed
    float speed = speedUp ? POWERED_SPEED : SHIP_SPEED;
    if (vel.x > speed) vel.x = speed;
    if (vel.x < -speed) vel.x = -speed;

    vel.x = std::clamp(vel.x, -speed, speed);
    vel.y = 0;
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

        // Prevent going over the top edge
        if (newPos.y < UI_HEIGHT - halfY) {
            newPos.y = UI_HEIGHT - halfY;
        }

        ship->setCenter(newPos);
    }
    else if (Keyboard::isKeyPressed(Keyboard::S)) {
        Vector2f newPos(ship->getCenter());
        newPos.y = newPos.y + (SHIP_SPEED * deltaMS);

        // Prevent going over the bottom edge
        if (newPos.y > SCREEN_Y - 3 * halfY) {
            newPos.y = SCREEN_Y - 3 * halfY;
        }

        ship->setCenter(newPos);
    }

    // Shoot
    bool space = Keyboard::isKeyPressed(Keyboard::Space);
    if (space && canShoot) {

        // Triple shot powerup
        float direction = (vel.x >= 0.0f) ? 1.0f : -1.0f;
        if (tripleShot) {
            tripleShoot(direction);
        }
        else {
            createBullet(direction);
        }

        shootSound.play();
    }

    canShoot = !space; // Only shoot once this frame (unless shoot up)
}

// Spawn a ship bullet
PhysicsRectangle& createBullet(float direction) {
    PhysicsRectangle& bullet = shipBullets.Create();

    bullet.onCollision = [hit = false, &bullet]
    (PhysicsBodyCollisionResult result) mutable {
        if (hit == true) return;

        for (PhysicsSprite& l : landers) {
            if (result.object2 == l)
            {
                if (isDestroyed(&l)) return;
                destroyedAliens.push_back(&l);

                hit = true;
                alienDieSound.play();

                numAliens--;
                score += 100;

                // Randomly spawn an item
                int r = rand() % 3;
                if (r == 0 && numItems < MAX_ITEMS) spawnItem(l.getCenter());

                world.RemovePhysicsBody(l);
                landers.QueueRemove(l);

                world.RemovePhysicsBody(bullet);
                shipBullets.QueueRemove(bullet);
                return;
            }
        }

        for (PhysicsSprite& m : mutants) {
            if (result.object2 == m)
            {
                if (isDestroyed(&m)) return;
                destroyedAliens.push_back(&m);

                hit = true;
                numAliens--;
                score += 300;

                // Randomly spawn an item
                int r = rand() % 3;
                if (r == 0 && numItems < MAX_ITEMS) spawnItem(m.getCenter());

                world.RemovePhysicsBody(m);
                mutants.QueueRemove(m);

                world.RemovePhysicsBody(bullet);
                shipBullets.QueueRemove(bullet);
                return;
            }
        }

        for (PhysicsSprite& b : alienBullets) {
            if (result.object2 == b) {
                hit = true;

                world.RemovePhysicsBody(bullet);
                shipBullets.QueueRemove(bullet);
                return;
            }
        }
    };

    float b_width = shootUp ? BULLET_WIDTH * 2 : BULLET_WIDTH;
    float b_height = shootUp ? BULLET_HEIGHT * 2 : BULLET_HEIGHT;
    bullet.setSize(Vector2f(b_width, b_height));
    bullet.setFillColor(Color::Green);
    bullet.setCenter(ship->getCenter());
    bullet.setVelocity(Vector2f(direction, 0.0f));
    world.AddPhysicsBody(bullet);
    return bullet;
}

// Triple shoot powerup
void tripleShoot(float direction) {
    for (int i = 0; i < 3; i++) {
        PhysicsRectangle& b = createBullet(direction);

        float y_offset = 0;
        if (i == 0) y_offset = BULLET_HEIGHT * 6;
        else if (i == 2) y_offset = -(BULLET_HEIGHT * 6);


        Vector2f pos = ship->getCenter();
        b.setCenter(Vector2f(pos.x, pos.y + y_offset));
    }
}

// Spawn an alien bullet
void createAlienBullet(PhysicsSprite& alien) {
    Vector2f alienPos = alien.getCenter();
    Vector2f shipPos = ship->getCenter();
    Vector2f direction = shipPos - alienPos;

    PhysicsSprite& bullet = alienBullets.Create();
    setPhysicsSprite(bullet, "assets/alienbullet.png", alien.getCenter(), direction * ALIEN_BULLET_SPEED);

    bullet.onCollision = [hit = false, &bullet, &alien]
    (PhysicsBodyCollisionResult result) mutable {
        if (hit == true) return;

        if (result.object2 == *ship)
        {
            hit = true;
            dieSound.play();
            lives--;
            world.RemovePhysicsBody(bullet);
            alienBullets.QueueRemove(bullet);
            return;
        }
        else if (result.object2 != alien) {
            hit = true;

            world.RemovePhysicsBody(bullet);
            alienBullets.QueueRemove(bullet);
            return;
        }
        };
}

// Draw a given object on the map
void drawMapDot(RectangleShape& mapBorder, Vector2f worldPos, Color color) {
    float ratio = MAP_WIDTH / WORLD_X;
    float shipX = ship->getCenter().x;

    // Wrap dots
    float x = worldPos.x - shipX;
    if (x > WORLD_X / 2.0f) {
        x -= WORLD_X;
    }
    else if (x < -WORLD_X / 2.0f) {
        x += WORLD_X;
    }

    // Get the dot position based on the position in the world
    float dotX = (MAP_X + MAP_WIDTH / 2.0f) + x * ratio;
    float dotY = (MAP_Y + ((worldPos.y - UI_HEIGHT) / WORLD_Y) * MAP_HEIGHT);
    if (dotX < MAP_X || dotX > MAP_X + MAP_WIDTH ||
        dotY < MAP_Y || dotY > MAP_Y + MAP_HEIGHT) {
        return;
    }

    RectangleShape dot;
    dot.setSize(Vector2f(DOT_SCALE, DOT_SCALE));
    dot.setOrigin(DOT_SCALE / 2.0f, DOT_SCALE / 2.0f);
    dot.setFillColor(color);
    dot.setPosition(dotX, dotY);
    window.draw(dot);
}

void moveBackgrounds(RectangleShape& bgOne, RectangleShape& bgTwo, float shipX) {
    RectangleShape* bgLeft = &bgTwo;
    RectangleShape* bgRight = &bgOne;

    if (bgOne.getPosition().x < bgTwo.getPosition().x) {
        bgLeft = &bgOne;
        bgRight = &bgTwo;
    }

    float width = WORLD_X / 2.0f;
    float margin = SCREEN_X / 2.0f;

    if (shipX < bgLeft->getPosition().x + margin) {
        Vector2f posRight = bgLeft->getPosition();
        posRight.x -= width;
        bgRight->setPosition(posRight);
    }
    else if (shipX > (bgRight->getPosition().x + width) - margin) {
        Vector2f posLeft = bgRight->getPosition();
        posLeft.x += width;
        bgLeft->setPosition(posLeft);
    }
}

void drawTrail() {
    Vector2f pos = ship->getCenter();
    Vector2f vel = ship->getVelocity();
    float direction = (vel.x >= 0.0f) ? 1.0f : -1.0f;

    Color color;
    Color r = Color::Red;
    Color y = Color::Yellow;
    if (rand() % 2 == 0) {
        color = r;
    }
    else {
        color = y;
    }

    // Random rotation for trail square
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<float> dist(0.0f, 360.0f);

    PhysicsRectangle& square = shipTrail.Create();
    square.setSize(Vector2f(TRAIL_SIZE, TRAIL_SIZE));
    square.setCenter(Vector2f(pos.x, pos.y));
    square.setVelocity(Vector2f(direction * 5, 0));
    square.setRotation(dist(gen));
    square.setFillColor(color);
}

// Helper to load a texture
void loadTex(Texture& tex, string filename) {
    if (!tex.loadFromFile(filename)) {
        cout << "Could not load " << filename << endl;
    }
}

// Get the size of a given text
Vector2f getTextSize(Text text) {
    FloatRect r = text.getGlobalBounds();
    return Vector2f(r.width, r.height);
}

// Check if the given alien has already been hit
bool isDestroyed(PhysicsSprite* alien) {
    for (PhysicsSprite* a : destroyedAliens) {
        if (a == alien) {
            return true;
        }
    }
    return false;
}