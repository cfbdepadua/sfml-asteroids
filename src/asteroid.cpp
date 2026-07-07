#include <SFML/Graphics.hpp>
#include <cmath>
#include <cstdlib>  // rand
#include <iostream>

void wrap(sf::Vector2f& position, float screenWidth, float screenHeight)
{
    /*if (position.x < 0) position.x = screenWidth;
    if (position.x > screenWidth) position.x = 0;
    if (position.y < 0) position.y = screenHeight;
    if (position.y > screenHeight) position.y = 0;*/
    //position.x = std::fmod((position.x + screenWidth), screenWidth);
    //position.y = std::fmod((position.y + screenHeight), screenHeight);
    if (position.x < -25) position.x = screenWidth + 25;   // 25 = margin (ship size)
    if (position.x > screenWidth + 25) position.x = -25;
    if (position.y < -25) position.y = screenHeight + 25;
    if (position.y > screenHeight + 25) position.y = -25;
}

sf::Sprite spawnAsteroid(const sf::Texture& tex, sf::Vector2f& velocity) {
    sf::Sprite asteroid(tex);
    asteroid.setOrigin(tex.getSize().x / 2, tex.getSize().y / 2);

    // Pick a random edge
    int edge = rand() % 4;
    sf::Vector2f pos;
    if (edge == 0) pos = {float(rand() % 800), 0.f};          // top
    else if (edge == 1) pos = {float(rand() % 800), 600.f};   // bottom
    else if (edge == 2) pos = {0.f, float(rand() % 600)};     // left
    else pos = {800.f, float(rand() % 600)};                  // right
    asteroid.setPosition(pos);

    // Random movement direction
    float angle = rand() % 360;
    float rad = angle * 3.14159f / 180.f;
    velocity = {std::cos(rad) * 100.f, std::sin(rad) * 100.f};

    return asteroid;
}


int main()
{
    sf::RenderWindow window(sf::VideoMode(800, 600), "My window");

    sf::Clock clock;


    float rotationSpeed = 180.f;    
    float thrust = 350.f; 
    float friction = 1.0f;       
    float brakeStrength = 4.0f; 
    sf::Vector2f velocity(0.f, 0.f);

    float fireCooldown = 0.25f;
    float timeSinceLastShot = 0.f;
    std::vector<std::pair<sf::CircleShape, sf::Vector2f>> bullets;
    std::vector<float> lifetimes;


    std::vector<std::pair<sf::Sprite, sf::Vector2f>> asteroids;
    std::vector<sf::CircleShape> asteroidHitboxes;
    std::vector<int> asteroidSizes;


    bool gameOver = false;
    bool win = false;



    sf::Texture shipTexture;
    if (!shipTexture.loadFromFile("assets/img/ship3.png"))
        return -1;


    sf::Sprite ship;
    ship.setTexture(shipTexture);
    ship.setOrigin(shipTexture.getSize().x / 2, shipTexture.getSize().y / 2);
    ship.setPosition(400, 300);



    sf::CircleShape shipHitbox(20.f);
    shipHitbox.setOrigin(20.f, 20.f);
    shipHitbox.setPosition(ship.getPosition());


    sf::Texture asteroidTexture;
    if (!asteroidTexture.loadFromFile("assets/img/asteroid.png"))
        return -1;


    sf::Sprite asteroid;
    asteroid.setTexture(asteroidTexture);
    asteroid.setOrigin(asteroidTexture.getSize().x / 2, asteroidTexture.getSize().y / 2);
    //asteroid.setPosition(200, 150);
    //asteroid.setScale(4.f,4.f);

    srand(static_cast<unsigned>(time(0))); // random seed


    //If you want splitting behavior (big breaks into medium, medium into small) → you’ll need this size system
    for (int i = 0; i < 2; i++) { // spawn 2 asteroids
        sf::Vector2f vel;
        sf::Sprite ast = spawnAsteroid(asteroidTexture, vel);

        // pick random size (1 = small, 2 = medium, 3 = big)
        int size = 1 + rand() % 3;  
        asteroidSizes.push_back(size);

        // scale based on size
        float scale = (size == 3 ? 3.f : size == 2 ? 2.f : 1.f);
        ast.setScale(scale, scale);

        // hitbox matches size
        float radius = (size == 3 ? 60.f : size == 2 ? 40.f : 20.f);
        sf::CircleShape hb(radius);
        hb.setOrigin(radius, radius);
        hb.setPosition(ast.getPosition());

        asteroids.push_back({ast, vel});
        asteroidHitboxes.push_back(hb);
    }



   
    while (window.isOpen())
    {
        float deltaTime = clock.restart().asSeconds();

        timeSinceLastShot += deltaTime;



        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
                window.close();
        }
        

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Space) && timeSinceLastShot >= fireCooldown)
        {
            sf::CircleShape bullet(3.f);
            bullet.setFillColor(sf::Color::White);
            bullet.setPosition(ship.getPosition());

            float angle = ship.getRotation() - 90.f;
            float rad = angle * 3.14159f / 180.f;

            sf::Vector2f velocity(std::cos(rad) * 250.f, std::sin(rad) * 250.f);
            bullets.push_back({bullet, velocity});
            lifetimes.push_back(1.2f); // bullet lives 1.2 seconds

            timeSinceLastShot = 0.f;
        }
        

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right))
            ship.rotate(rotationSpeed * deltaTime);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left))
            ship.rotate(-rotationSpeed * deltaTime);
        
        
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up))
        {
            float angle = ship.getRotation() - 90.f;
            float rad = angle * 3.14159f / 180.f;

            velocity.x += std::cos(rad) * thrust * deltaTime;
            velocity.y += std::sin(rad) * thrust * deltaTime;
        }


        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down))
        {
            velocity -= velocity * brakeStrength * deltaTime;
        }


        velocity -= velocity * friction * deltaTime;
        

        ship.move(velocity * deltaTime);

        sf::Vector2f pos = ship.getPosition();
        wrap(pos, 800, 600);
        ship.setPosition(pos);

        for (auto& b : bullets)
            b.first.move(b.second * deltaTime);

        int idx = 0;
        for (auto& a : asteroids) {
            a.first.move(a.second * deltaTime);

            sf::Vector2f apos = a.first.getPosition();
            wrap(apos, 800, 600);
            a.first.setPosition(apos);

            // update hitbox position
            asteroidHitboxes[idx].setPosition(apos);
            idx++;
        }

        shipHitbox.setPosition(ship.getPosition());

        // Update bullets       //Update & clean(lifetime) bullets before checking collisions.
        for (size_t i = 0; i < bullets.size(); i++) {
            sf::Vector2f pos = bullets[i].first.getPosition();
            pos += bullets[i].second * deltaTime;   // <-- bullet movement
            wrap(pos, 800, 600);                // <-- screen wrapping
            bullets[i].first.setPosition(pos);

            lifetimes[i] -= deltaTime;          // reduce lifetime
        }


        // Remove expired bullets
        for (int i = static_cast<int>(bullets.size()) - 1; i >= 0; i--) {
            if (lifetimes[i] <= 0.f) {
                bullets.erase(bullets.begin() + i);
                lifetimes.erase(lifetimes.begin() + i);
            }
        }

        // check collisions
        bool collision = false;
        for (auto& aHitbox : asteroidHitboxes) {
            sf::Vector2f diff = shipHitbox.getPosition() - aHitbox.getPosition();
            float distance = std::sqrt(diff.x * diff.x + diff.y * diff.y);

            if (distance < shipHitbox.getRadius() + aHitbox.getRadius()) {
                collision = true;
                break;
            }
        }

        for (int i = 0; i < bullets.size(); i++) {
            bool bulletHit = false;

            for (int j = 0; j < asteroids.size(); j++) {
                sf::Vector2f diff = bullets[i].first.getPosition() - asteroidHitboxes[j].getPosition();
                float distance = std::sqrt(diff.x * diff.x + diff.y * diff.y);

                if (distance < bullets[i].first.getRadius() + asteroidHitboxes[j].getRadius()) {
                    int size = asteroidSizes[j];

                    if (size > 1) { // split if big or medium
                        float newRadius = (size == 3 ? 40.f : 20.f);

                        for (int k = 0; k < 2; k++) {
                            // Sprite
                            sf::Sprite newAsteroid = asteroids[j].first;
                            newAsteroid.setPosition(asteroidHitboxes[j].getPosition());
                            newAsteroid.setScale(newAsteroid.getScale().x * 0.5f, newAsteroid.getScale().y * 0.5f);

                            // Velocity
                            float angle = (rand() % 360) * 3.14159f / 180.f;
                            sf::Vector2f newVel(std::cos(angle) * 100.f, std::sin(angle) * 100.f);

                            // Hitbox
                            sf::CircleShape newHitbox(newRadius);
                            newHitbox.setOrigin(newRadius, newRadius);
                            newHitbox.setPosition(newAsteroid.getPosition());

                            // Push into vectors
                            asteroids.push_back({newAsteroid, newVel});
                            asteroidHitboxes.push_back(newHitbox);
                            asteroidSizes.push_back(size - 1);
                        }
                    }

                    // Remove hit asteroid
                    asteroids.erase(asteroids.begin() + j);
                    asteroidHitboxes.erase(asteroidHitboxes.begin() + j);
                    asteroidSizes.erase(asteroidSizes.begin() + j);

                    // Remove bullet
                    bullets.erase(bullets.begin() + i);

                    bulletHit = true;
                    break;
                }
            }

            if (bulletHit) i--;
        }


        if (collision){
            gameOver = true;
            win = false;
        }

        // Check win (all asteroids destroyed)
        if (asteroids.empty()) {
            gameOver = true;
            win = true;
        }

        window.clear(sf::Color::Black);

        if (!gameOver) {
            // Draw normal game
            for (auto& b : bullets)
                window.draw(b.first);
            for (auto& a : asteroids)
                window.draw(a.first);
            window.draw(ship);
        } else {
            sf::Font font;

            if (!font.loadFromFile("arial.ttf")) {
                std::cerr << "Could not load font!\n";
            } else {
                sf::Text text;
                text.setFont(font);
                text.setCharacterSize(40);
                text.setFillColor(sf::Color::White);
                text.setString(win ? "YOU WIN!" : "GAME OVER");
                text.setPosition(250, 250);
                window.draw(text);
            }
        }  

        
        window.display();
    }

    return 0;
}